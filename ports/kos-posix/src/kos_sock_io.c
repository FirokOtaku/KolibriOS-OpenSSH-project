/*
 * Route POSIX write/read/close on Kolibri socket/pipe fds.
 * Linked with ld --wrap=write --wrap=read --wrap=close so __real_* reach newlib.
 */
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <kos_posix/pipe.h>
#include <kos_posix/sock.h>

ssize_t __real_write(int fd, const void *buf, size_t cnt);
ssize_t __real_read(int fd, void *buf, size_t cnt);
int __real_close(int fd);
int kos_sock_close(int sockfd);

ssize_t __wrap_write(int fd, const void *buf, size_t cnt)
{
	if (kos_sock_is_socket(fd))
		return send(fd, buf, cnt, 0);
	if (kos_pipe_is_pipe(fd))
		return kos_pipe_write(fd, buf, cnt);
	return __real_write(fd, buf, cnt);
}

ssize_t __wrap_read(int fd, void *buf, size_t cnt)
{
	if (kos_sock_is_socket(fd))
		return recv(fd, buf, cnt, 0);
	if (kos_pipe_is_pipe(fd))
		return kos_pipe_read(fd, buf, cnt);
	return __real_read(fd, buf, cnt);
}

int __wrap_close(int fd)
{
	if (kos_sock_is_socket(fd))
		return kos_sock_close(fd);
	if (kos_pipe_is_pipe(fd))
		return kos_pipe_close(fd);
	return __real_close(fd);
}
