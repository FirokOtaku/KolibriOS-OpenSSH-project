#ifndef KOS_POSIX_FCNTL_H
#define KOS_POSIX_FCNTL_H

#include_next <fcntl.h>

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

#ifndef O_NONBLOCK
#define O_NONBLOCK 0x0004
#endif

#ifndef F_SETFD
#define F_SETFD 2
#endif
#ifndef FD_CLOEXEC
#define FD_CLOEXEC 1
#endif

#ifndef F_GETFL
#define F_GETFL 3
#endif
#ifndef F_SETFL
#define F_SETFL 4
#endif

#endif /* KOS_POSIX_FCNTL_H */