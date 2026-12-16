/*
 * Userspace ring-buffer pipes (nonblocking + select-friendly).
 */
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/ksys.h>

#include <kos_posix/pipe.h>

#define KOS_PIPE_MAX_ENDS 32
#define KOS_PIPE_BUFSZ 4096

struct kos_pipe_buf {
	unsigned char data[KOS_PIPE_BUFSZ];
	unsigned head; /* next read index */
	unsigned count;
	int readers;
	int writers;
	volatile int lock;
};

struct kos_pipe_end {
	int in_use;
	int is_write; /* 0=read end, 1=write end */
	int nonblock;
	struct kos_pipe_buf *buf;
};

static struct kos_pipe_end ends[KOS_PIPE_MAX_ENDS];
static int next_slot;

static void
kos_pipe_lock(struct kos_pipe_buf *b)
{
	while (__sync_lock_test_and_set(&b->lock, 1))
		_ksys_thread_yield();
}

static void
kos_pipe_unlock(struct kos_pipe_buf *b)
{
	__sync_lock_release(&b->lock);
}

static int
fd_to_slot(int fd)
{
	if (fd < KOS_PIPEFD_BASE || fd >= KOS_PIPEFD_BASE + KOS_PIPE_MAX_ENDS)
		return -1;
	return fd - KOS_PIPEFD_BASE;
}

bool
kos_pipe_is_pipe(int fd)
{
	int s = fd_to_slot(fd);
	return s >= 0 && ends[s].in_use;
}

static int
alloc_end(struct kos_pipe_buf *buf, int is_write)
{
	int i, start;

	start = next_slot;
	for (i = 0; i < KOS_PIPE_MAX_ENDS; i++) {
		int s = (start + i) % KOS_PIPE_MAX_ENDS;
		if (!ends[s].in_use) {
			ends[s].in_use = 1;
			ends[s].is_write = is_write;
			ends[s].nonblock = 1; /* OpenSSH wants nonblock */
			ends[s].buf = buf;
			next_slot = (s + 1) % KOS_PIPE_MAX_ENDS;
			return KOS_PIPEFD_BASE + s;
		}
	}
	errno = EMFILE;
	return -1;
}

int
pipe(int pfd[2])
{
	struct kos_pipe_buf *buf;
	int rfd, wfd;

	if (!pfd) {
		errno = EFAULT;
		return -1;
	}
	buf = calloc(1, sizeof(*buf));
	if (!buf) {
		errno = ENOMEM;
		return -1;
	}
	buf->readers = 1;
	buf->writers = 1;

	rfd = alloc_end(buf, 0);
	if (rfd < 0) {
		free(buf);
		return -1;
	}
	wfd = alloc_end(buf, 1);
	if (wfd < 0) {
		ends[fd_to_slot(rfd)].in_use = 0;
		ends[fd_to_slot(rfd)].buf = NULL;
		free(buf);
		return -1;
	}
	pfd[0] = rfd;
	pfd[1] = wfd;
	return 0;
}

bool
kos_pipe_readable(int fd)
{
	int s = fd_to_slot(fd);
	struct kos_pipe_buf *b;
	int ready;

	if (s < 0 || !ends[s].in_use || ends[s].is_write)
		return false;
	b = ends[s].buf;
	kos_pipe_lock(b);
	ready = (b->count > 0) || (b->writers == 0);
	kos_pipe_unlock(b);
	return ready;
}

bool
kos_pipe_writable(int fd)
{
	int s = fd_to_slot(fd);
	struct kos_pipe_buf *b;
	int ready;

	if (s < 0 || !ends[s].in_use || !ends[s].is_write)
		return false;
	b = ends[s].buf;
	kos_pipe_lock(b);
	ready = (b->count < KOS_PIPE_BUFSZ) || (b->readers == 0);
	kos_pipe_unlock(b);
	return ready;
}

ssize_t
kos_pipe_read(int fd, void *buf, size_t n)
{
	int s = fd_to_slot(fd);
	struct kos_pipe_buf *b;
	unsigned char *dst = buf;
	size_t got = 0;

	if (s < 0 || !ends[s].in_use || ends[s].is_write) {
		errno = EBADF;
		return -1;
	}
	if (n == 0)
		return 0;
	b = ends[s].buf;
	kos_pipe_lock(b);
	if (b->count == 0) {
		if (b->writers == 0) {
			kos_pipe_unlock(b);
			return 0; /* EOF */
		}
		if (ends[s].nonblock) {
			kos_pipe_unlock(b);
			errno = EWOULDBLOCK;
			return -1;
		}
		/* blocking: unlock and yield */
		while (b->count == 0 && b->writers > 0) {
			kos_pipe_unlock(b);
			_ksys_thread_yield();
			kos_pipe_lock(b);
		}
		if (b->count == 0) {
			kos_pipe_unlock(b);
			return 0;
		}
	}
	while (got < n && b->count > 0) {
		dst[got++] = b->data[b->head];
		b->head = (b->head + 1) % KOS_PIPE_BUFSZ;
		b->count--;
	}
	kos_pipe_unlock(b);
	return (ssize_t)got;
}

ssize_t
kos_pipe_write(int fd, const void *buf, size_t n)
{
	int s = fd_to_slot(fd);
	struct kos_pipe_buf *b;
	const unsigned char *src = buf;
	size_t put = 0;

	if (s < 0 || !ends[s].in_use || !ends[s].is_write) {
		errno = EBADF;
		return -1;
	}
	if (n == 0)
		return 0;
	b = ends[s].buf;
	kos_pipe_lock(b);
	if (b->readers == 0) {
		kos_pipe_unlock(b);
		errno = EPIPE;
		return -1;
	}
	if (b->count >= KOS_PIPE_BUFSZ) {
		if (ends[s].nonblock) {
			kos_pipe_unlock(b);
			errno = EWOULDBLOCK;
			return -1;
		}
		while (b->count >= KOS_PIPE_BUFSZ && b->readers > 0) {
			kos_pipe_unlock(b);
			_ksys_thread_yield();
			kos_pipe_lock(b);
		}
		if (b->readers == 0) {
			kos_pipe_unlock(b);
			errno = EPIPE;
			return -1;
		}
	}
	while (put < n && b->count < KOS_PIPE_BUFSZ) {
		unsigned tail = (b->head + b->count) % KOS_PIPE_BUFSZ;
		b->data[tail] = src[put++];
		b->count++;
	}
	kos_pipe_unlock(b);
	if (put == 0) {
		errno = EWOULDBLOCK;
		return -1;
	}
	return (ssize_t)put;
}

ssize_t
kos_pipe_read_wait(int fd, void *buf, size_t n)
{
	int s = fd_to_slot(fd);
	int saved;
	ssize_t r;

	if (s < 0 || !ends[s].in_use) {
		errno = EBADF;
		return -1;
	}
	saved = ends[s].nonblock;
	ends[s].nonblock = 0;
	r = kos_pipe_read(fd, buf, n);
	ends[s].nonblock = saved;
	return r;
}

ssize_t
kos_pipe_write_wait(int fd, const void *buf, size_t n)
{
	int s = fd_to_slot(fd);
	int saved;
	ssize_t r;
	size_t off = 0;
	const char *p = buf;

	if (s < 0 || !ends[s].in_use) {
		errno = EBADF;
		return -1;
	}
	saved = ends[s].nonblock;
	ends[s].nonblock = 0;
	while (off < n) {
		r = kos_pipe_write(fd, p + off, n - off);
		if (r < 0) {
			ends[s].nonblock = saved;
			return off > 0 ? (ssize_t)off : -1;
		}
		off += (size_t)r;
	}
	ends[s].nonblock = saved;
	return (ssize_t)off;
}

int
kos_pipe_close(int fd)
{
	int s = fd_to_slot(fd);
	struct kos_pipe_buf *b;

	if (s < 0 || !ends[s].in_use) {
		errno = EBADF;
		return -1;
	}
	b = ends[s].buf;
	kos_pipe_lock(b);
	if (ends[s].is_write) {
		if (b->writers > 0)
			b->writers--;
	} else {
		if (b->readers > 0)
			b->readers--;
	}
	ends[s].in_use = 0;
	ends[s].buf = NULL;
	if (b->readers == 0 && b->writers == 0) {
		kos_pipe_unlock(b);
		free(b);
		return 0;
	}
	kos_pipe_unlock(b);
	return 0;
}

int
kos_pipe_fcntl(int fd, int cmd, int arg)
{
	int s = fd_to_slot(fd);

	if (s < 0 || !ends[s].in_use) {
		errno = EBADF;
		return -1;
	}
	switch (cmd) {
	case F_GETFL:
		return O_RDWR | (ends[s].nonblock ? O_NONBLOCK : 0);
	case F_SETFL:
		ends[s].nonblock = (arg & O_NONBLOCK) ? 1 : 0;
		return 0;
	case F_SETFD:
		return 0; /* CLOEXEC ignored */
	default:
		errno = EINVAL;
		return -1;
	}
}
