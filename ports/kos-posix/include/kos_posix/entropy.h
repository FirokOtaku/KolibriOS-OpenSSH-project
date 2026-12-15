#ifndef KOS_POSIX_ENTROPY_H
#define KOS_POSIX_ENTROPY_H

#include <stddef.h>

/* Fill buf with mixed user/kernel jitter (>=32 B recommended for crypto). */
int kos_entropy_bytes(void *buf, size_t len);

#endif /* KOS_POSIX_ENTROPY_H */