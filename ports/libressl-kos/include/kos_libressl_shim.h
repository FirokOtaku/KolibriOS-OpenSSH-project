/* Kolibri/libressl-kos: forced via -include for LibreSSL builds. */
#ifndef KOS_LIBRESSL_SHIM_H
#define KOS_LIBRESSL_SHIM_H

#include <stdint.h>

/* newlib provides clockid_t + clock_gettime */
#ifndef HAVE_CLOCK_GETTIME
#define HAVE_CLOCK_GETTIME 1
#endif

/* Make LibreSSL compat/endian.h include_next into our endian.h */
#ifndef HAVE_ENDIAN_H
#define HAVE_ENDIAN_H 1
#endif

/* Also provide endian macros directly so crypto_internal.h works even if
 * compat/endian.h is included without picking up our header. */
#ifndef KOS_LIBRESSL_ENDIAN_MACROS
#define KOS_LIBRESSL_ENDIAN_MACROS
#ifndef LITTLE_ENDIAN
#define LITTLE_ENDIAN 1234
#define BIG_ENDIAN 4321
#define BYTE_ORDER LITTLE_ENDIAN
#endif
#ifndef be32toh
#define htobe16(x) __builtin_bswap16((uint16_t)(x))
#define be16toh(x) __builtin_bswap16((uint16_t)(x))
#define htole16(x) ((uint16_t)(x))
#define le16toh(x) ((uint16_t)(x))
#define htobe32(x) __builtin_bswap32((uint32_t)(x))
#define be32toh(x) __builtin_bswap32((uint32_t)(x))
#define htole32(x) ((uint32_t)(x))
#define le32toh(x) ((uint32_t)(x))
#define htobe64(x) __builtin_bswap64((uint64_t)(x))
#define be64toh(x) __builtin_bswap64((uint64_t)(x))
#define htole64(x) ((uint64_t)(x))
#define le64toh(x) ((uint64_t)(x))
#define betoh16(x) be16toh(x)
#define betoh32(x) be32toh(x)
#define betoh64(x) be64toh(x)
#endif
#endif

/* Kolibri has no usable UDP/IPv6 BIO path yet. */
#ifndef OPENSSL_NO_DGRAM
#define OPENSSL_NO_DGRAM
#endif

#endif /* KOS_LIBRESSL_SHIM_H */
