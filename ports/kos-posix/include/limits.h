#ifndef KOS_POSIX_LIMITS_H
#define KOS_POSIX_LIMITS_H

#include_next <limits.h>

#ifndef SSIZE_MAX
#define SSIZE_MAX INT_MAX
#endif

#endif