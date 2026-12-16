#ifndef KOS_POSIX_ERRNO_H
#define KOS_POSIX_ERRNO_H

#include_next <errno.h>

#ifndef EBADF
#define EBADF 9
#endif
#ifndef EPIPE
#define EPIPE 32
#endif
#ifndef ESRCH
#define ESRCH 3
#endif
#ifndef ENAMETOOLONG
#define ENAMETOOLONG 91
#endif
#ifndef ECHILD
#define ECHILD 10
#endif
#ifndef EAFNOSUPPORT
#define EAFNOSUPPORT 97
#endif
#ifndef EPFNOSUPPORT
#define EPFNOSUPPORT 96
#endif
#ifndef ERANGE
#define ERANGE 34
#endif
#ifndef EMFILE
#define EMFILE 24
#endif
#ifndef ENFILE
#define ENFILE 23
#endif
#ifndef ECONNABORTED
#define ECONNABORTED 53
#endif
#ifndef ENOSPC
#define ENOSPC 28
#endif
#ifndef EEXIST
#define EEXIST 17
#endif
#ifndef ENOTTY
#define ENOTTY 25
#endif
#ifndef ELOOP
#define ELOOP 40
#endif

#endif