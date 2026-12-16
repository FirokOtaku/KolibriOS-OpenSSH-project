#ifndef KOS_POSIX_POLL_H
#define KOS_POSIX_POLL_H

#include <sys/types.h>

#define POLLIN   0x001
#define POLLOUT  0x004
#define POLLERR  0x008
#define POLLHUP  0x010
#define POLLNVAL 0x020

struct pollfd {
    int fd;
    short events;
    short revents;
};

struct timespec;
typedef unsigned int nfds_t;

int poll(struct pollfd *fds, unsigned int nfds, int timeout_ms);
int ppoll(struct pollfd *fds, nfds_t nfds, const struct timespec *timeout,
    const void *sigmask);

#endif /* KOS_POSIX_POLL_H */