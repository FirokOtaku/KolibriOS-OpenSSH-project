#ifndef KOS_POSIX_SYS_SELECT_H
#define KOS_POSIX_SYS_SELECT_H

#include <sys/time.h>
#include <sys/types.h>

typedef unsigned long int fd_mask;

/*
 * Must stay in sync with OpenSSH objects already built against this header.
 * Synthetic fds that participate in select/poll must be < FD_SETSIZE:
 *   sockets: 32..95 (KOS_SOCKFD_BASE)
 *   pipes:   96..127 (KOS_PIPEFD_BASE, see pipe.h)
 * openpty placeholders (~200+) are not polled on the kos_do_exec path.
 */
#ifndef FD_SETSIZE
#define FD_SETSIZE 128
#endif

typedef struct {
    fd_mask fds_bits[(FD_SETSIZE + (sizeof(fd_mask) * 8 - 1)) / (sizeof(fd_mask) * 8)];
} fd_set;

#define FD_ZERO(set)     do {         unsigned _i;         for (_i = 0; _i < sizeof(*(set)) / sizeof(fd_mask); _i++)             (set)->fds_bits[_i] = 0;     } while (0)

#define FD_SET(fd, set)     do {         if ((fd) >= 0 && (fd) < FD_SETSIZE)             (set)->fds_bits[(fd) / (sizeof(fd_mask) * 8)] |=                 ((fd_mask)1 << ((fd) % (sizeof(fd_mask) * 8)));     } while (0)

#define FD_CLR(fd, set)     do {         if ((fd) >= 0 && (fd) < FD_SETSIZE)             (set)->fds_bits[(fd) / (sizeof(fd_mask) * 8)] &=                 ~((fd_mask)1 << ((fd) % (sizeof(fd_mask) * 8)));     } while (0)

#define FD_ISSET(fd, set)     ((fd) >= 0 && (fd) < FD_SETSIZE &&      (((set)->fds_bits[(fd) / (sizeof(fd_mask) * 8)] &         ((fd_mask)1 << ((fd) % (sizeof(fd_mask) * 8)))) != 0))

int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout);

#endif /* KOS_POSIX_SYS_SELECT_H */
