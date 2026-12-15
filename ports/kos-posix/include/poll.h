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

int poll(struct pollfd *fds, unsigned int nfds, int timeout_ms);

#endif /* KOS_POSIX_POLL_H */