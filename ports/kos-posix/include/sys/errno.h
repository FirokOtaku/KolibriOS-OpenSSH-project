/*
 * Subset of errno values for kos-posix socket stubs.
 * Kolibri kernel socket errors use a different numbering (see network.inc);
 * we only map a few for C callers.
 */
#ifndef KOS_POSIX_SYS_ERRNO_H
#define KOS_POSIX_SYS_ERRNO_H

#define ENOENT       2
#define ESRCH        3
#define EINTR        4
#define EIO          5
#define EPIPE        32
#define EAGAIN       11
#define ENOMEM       12
#define EACCES       13
#define EFAULT       14
#define EBUSY        16
#define EINVAL       22
#define ENOSYS       38
#define EINPROGRESS  36
#define EWOULDBLOCK  EAGAIN
#define ENOBUFS      105
#define ENOTCONN     107
#define EADDRINUSE   98
#define EOPNOTSUPP   95
#define ECONNREFUSED 111
#define ETIMEDOUT    110
#define ECONNRESET   104
#define EMSGSIZE     90
#define EROFS        30
#define EPERM       1
#define ENOTDIR       20

extern int errno;

#endif /* KOS_POSIX_SYS_ERRNO_H */