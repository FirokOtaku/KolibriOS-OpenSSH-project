/*
 * Link-time POSIX/OpenSSH stubs for KolibriOS client MVP (minimal behavior).
 */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/select.h>

#include <kos_posix/entropy.h>
#include <dirent.h>
#include <netdb.h>
#include <poll.h>
#include <pwd.h>
#include <grp.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
extern int errno;
#include <sys/ksys.h>
#include <sys/termios.h>

char *environ[1];

int dup(int fd)
{
	if (fd < 0) {
		errno = EBADF;
		return -1;
	}
	return fd;
}

int dup2(int oldfd, int newfd)
{
	(void)oldfd;
	if (newfd < 0) {
		errno = EBADF;
		return -1;
	}
	return newfd;
}

/* pipe() implemented in kos_pipe.c */

int socketpair(int domain, int type, int protocol, int sv[2])
{
	(void)domain;
	(void)type;
	(void)protocol;
	if (!sv) {
		errno = EFAULT;
		return -1;
	}
	sv[0] = sv[1] = -1;
	errno = ENOSYS;
	return -1;
}

int daemon(int nochdir, int noclose)
{
	(void)nochdir;
	(void)noclose;
	return 0;
}

mode_t umask(mode_t mask)
{
	static mode_t cur;
	mode_t old = cur;
	cur = mask;
	return old;
}

int gethostname(char *name, size_t len)
{
	const char *h = "kolibri";
	if (!name || len == 0)
		return -1;
	strncpy(name, h, len - 1);
	name[len - 1] = '\0';
	return 0;
}

int unsetenv(const char *name)
{
	(void)name;
	return 0;
}

struct servent *getservbyname(const char *name, const char *proto)
{
	static struct servent se;
	static char pname[16];
	static char sname[32];
	static char *aliases[1];
	(void)proto;
	if (!name)
		return NULL;
	if (strcmp(name, "ssh") == 0) {
		se.s_name = sname;
		strncpy(sname, "ssh", sizeof(sname) - 1);
		se.s_port = htons(22);
	} else {
		se.s_name = sname;
		strncpy(sname, name, sizeof(sname) - 1);
		se.s_port = htons(0);
	}
	se.s_proto = pname;
	strncpy(pname, proto ? proto : "tcp", sizeof(pname) - 1);
	aliases[0] = NULL;
	se.s_aliases = aliases;
	return &se;
}

ssize_t getline(char **lineptr, size_t *n, FILE *stream)
{
	char buf[4096];
	char *p;
	size_t len;

	if (!lineptr || !n || !stream)
		return -1;
	if (!fgets(buf, sizeof(buf), stream))
		return -1;
	len = strlen(buf);
	if (*n < len + 1) {
		p = realloc(*lineptr, len + 1);
		if (!p)
			return -1;
		*lineptr = p;
		*n = len + 1;
	}
	memcpy(*lineptr, buf, len + 1);
	return (ssize_t)len;
}

FILE *popen(const char *cmd, const char *mode)
{
	(void)cmd;
	(void)mode;
	errno = ENOSYS;
	return NULL;
}

int pclose(FILE *stream)
{
	(void)stream;
	errno = ENOSYS;
	return -1;
}

int rmdir(const char *path)
{
	(void)path;
	errno = ENOSYS;
	return -1;
}

int ioctl(int fd, unsigned long request, ...)
{
	(void)fd;
	(void)request;
	errno = ENOTTY;
	return -1;
}

int execv(const char *path, char *const argv[])
{
	(void)path;
	(void)argv;
	errno = ENOSYS;
	return -1;
}

int execve(const char *path, char *const argv[], char *const envp[])
{
	(void)path;
	(void)argv;
	(void)envp;
	errno = ENOSYS;
	return -1;
}

int execl(const char *path, const char *arg, ...)
{
	(void)path;
	(void)arg;
	errno = ENOSYS;
	return -1;
}

int execlp(const char *file, const char *arg, ...)
{
	(void)file;
	(void)arg;
	errno = ENOSYS;
	return -1;
}

void arc4random_stir(void)
{
}

uint32_t arc4random(void)
{
	uint32_t v;
	kos_entropy_bytes(&v, sizeof(v));
	return v;
}

void arc4random_buf(void *buf, size_t n)
{
	kos_entropy_bytes(buf, n);
}

uint32_t arc4random_uniform(uint32_t upper_bound)
{
	if (upper_bound <= 1)
		return 0;
	return arc4random() % upper_bound;
}

int getsockname(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
	if (!addr || !addrlen || *addrlen < sizeof(struct sockaddr_in)) {
		errno = EINVAL;
		return -1;
	}
	memset(addr, 0, sizeof(struct sockaddr_in));
	((struct sockaddr_in *)addr)->sin_family = AF_INET;
	((struct sockaddr_in *)addr)->sin_addr.s_addr = htonl(INADDR_ANY);
	*addrlen = sizeof(struct sockaddr_in);
	(void)sockfd;
	return 0;
}

int shutdown(int sockfd, int how)
{
	(void)how;
	return close(sockfd);
}

int getdtablesize(void)
{
	return 256;
}

int utimes(const char *path, const struct timeval *times)
{
	(void)path;
	(void)times;
	return 0;
}

int chown(const char *path, uid_t owner, gid_t group)
{
	(void)path;
	(void)owner;
	(void)group;
	return 0;
}

int chmod(const char *path, mode_t mode)
{
	(void)path;
	(void)mode;
	return 0;
}

int mkdir(const char *path, mode_t mode)
{
	(void)path;
	(void)mode;
	errno = ENOSYS;
	return -1;
}

char *realpath(const char *path, char *resolved)
{
	size_t n;
	if (!path) {
		errno = EINVAL;
		return NULL;
	}
	n = strlen(path);
	if (resolved) {
		if (n >= PATH_MAX) {
			errno = ENAMETOOLONG;
			return NULL;
		}
		memcpy(resolved, path, n + 1);
		return resolved;
	}
	return strdup(path);
}

int nanosleep(const struct timespec *req, struct timespec *rem)
{
	unsigned ms = 0;
	if (req)
		ms = (unsigned)(req->tv_sec * 1000u + req->tv_nsec / 1000000u);
	if (rem) {
		rem->tv_sec = 0;
		rem->tv_nsec = 0;
	}
	_ksys_wait_event_timeout(ms);
	return 0;
}

int pselect(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
    const struct timespec *timeout, const sigset_t *sigmask)
{
	struct timeval tv, *tvp = NULL;
	(void)sigmask;
	if (timeout) {
		tv.tv_sec = timeout->tv_sec;
		tv.tv_usec = timeout->tv_nsec / 1000;
		tvp = &tv;
	}
	return select(nfds, readfds, writefds, exceptfds, tvp);
}

/* Provided by openbsd-compat fmt_scaled.o / mktemp.o (restored in P1-3). */
#if 0
int scan_scaled(char *scaled, long long *result)
{
	char *end;
	long long v;

	if (!scaled || !result)
		return -1;
	v = strtoll(scaled, &end, 10);
	if (end == scaled)
		return -1;
	*result = v;
	return 0;
}

int _ssh_mkstemp(char *template)
{
	if (!template) {
		errno = EINVAL;
		return -1;
	}
	return open(template, O_RDWR | O_CREAT | O_TRUNC, 0600);
}
#endif

int setitimer(int which, const struct itimerval *value, struct itimerval *ovalue)
{
	(void)which;
	(void)value;
	if (ovalue) {
		ovalue->it_interval.tv_sec = 0;
		ovalue->it_interval.tv_usec = 0;
		ovalue->it_value.tv_sec = 0;
		ovalue->it_value.tv_usec = 0;
	}
	return 0;
}

int getitimer(int which, struct itimerval *value)
{
	(void)which;
	if (!value) {
		errno = EFAULT;
		return -1;
	}
	value->it_interval.tv_sec = 0;
	value->it_interval.tv_usec = 0;
	value->it_value.tv_sec = 0;
	value->it_value.tv_usec = 0;
	return 0;
}

int setgroups(int ngroups, const gid_t *grouplist)
{
	(void)ngroups;
	(void)grouplist;
	return 0;
}

int chroot(const char *path)
{
	(void)path;
	errno = ENOSYS;
	return -1;
}


char *getcwd(char *buf, size_t size)
{
	int alloc = 0;

	if (buf != NULL && size == 0) {
		errno = EINVAL;
		return NULL;
	}
	if (buf == NULL) {
		if (size == 0)
			size = 1024;
		buf = malloc(size);
		if (!buf) {
			errno = ENOMEM;
			return NULL;
		}
		alloc = 1;
	}
	_ksys_getcwd(buf, (int)size);
	if (buf[0] == '\0') {
		if (alloc)
			free(buf);
		errno = ENOENT;
		return NULL;
	}
	(void)alloc;
	return buf;
}

int chdir(const char *path)
{
	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	_ksys_setcwd((char *)path);
	return 0;
}

ssize_t readlink(const char *path, char *buf, size_t bufsiz)
{
	(void)path;
	(void)buf;
	(void)bufsiz;
	errno = EINVAL;
	return -1;
}

int symlink(const char *path1, const char *path2)
{
	(void)path1;
	(void)path2;
	errno = ENOSYS;
	return -1;
}

int fsync(int fd)
{
	(void)fd;
	return 0;
}

int ftruncate(int fd, off_t length)
{
	(void)fd;
	(void)length;
	errno = ENOSYS;
	return -1;
}

int truncate(const char *path, off_t length)
{
	(void)path;
	(void)length;
	errno = ENOSYS;
	return -1;
}

char *ttyname(int fd)
{
	(void)fd;
	return NULL;
}

int getgroups(int size, gid_t list[])
{
	if (size < 0) {
		errno = EINVAL;
		return -1;
	}
	if (size == 0)
		return 1;
	if (list)
		list[0] = getgid();
	return 1;
}




int tcsendbreak(int fd, int duration)
{
	(void)fd;
	(void)duration;
	return 0;
}
