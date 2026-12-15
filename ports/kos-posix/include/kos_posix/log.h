#ifndef KOS_POSIX_LOG_H
#define KOS_POSIX_LOG_H

/* Requires newlib sys/ksys.h on the include path (debug board output). */
#include <sys/ksys.h>

static inline void kos_log_line(const char *s)
{
    _ksys_debug_puts(s);
    _ksys_debug_putc('\n');
}

#endif /* KOS_POSIX_LOG_H */