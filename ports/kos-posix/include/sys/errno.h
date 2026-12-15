/*
 * Subset of errno values for kos-posix socket stubs.
 * Kolibri kernel socket errors use a different numbering (see network.inc);
 * we only map a few for C callers.
 */
#ifndef KOS_POSIX_SYS_ERRNO_H
#define KOS_POSIX_SYS_ERRNO_H

#define ENOENT      2
#define EINTR       4
#define EAGAIN      11
#define ENOMEM      12
#define EACCES      13
#define EFAULT      14
#define EBUSY       16
#define EINVAL      22
#define EOPNOTSUPP  95
#define EADDRINUSE  98
#define ECONNREFUSED 111
#define ETIMEDOUT   110

extern int errno;

#endif /* KOS_POSIX_SYS_ERRNO_H */