/*
 * Extend Kolibri newlib sys/types.h (include path puts kos-posix before SDK).
 */
#ifndef KOS_POSIX_SYS_TYPES_H
#define KOS_POSIX_SYS_TYPES_H

#include_next <sys/types.h>

#include <stdint.h>

#ifndef u_int8_t
typedef uint8_t u_int8_t;
typedef uint16_t u_int16_t;
typedef uint32_t u_int32_t;
typedef uint64_t u_int64_t;
#endif

#ifndef u_short
typedef uint16_t u_short;
#endif

#endif /* KOS_POSIX_SYS_TYPES_H */