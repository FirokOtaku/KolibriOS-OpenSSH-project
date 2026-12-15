#ifndef KOS_POSIX_FCNTL_H
#define KOS_POSIX_FCNTL_H

#include <sys/types.h>

#define O_NONBLOCK 0x0004
#define O_RDONLY   0x0000
#define O_WRONLY   0x0001
#define O_RDWR     0x0002

#define F_GETFL 3
#define F_SETFL 4

int fcntl(int fd, int cmd, ...);

#endif /* KOS_POSIX_FCNTL_H */