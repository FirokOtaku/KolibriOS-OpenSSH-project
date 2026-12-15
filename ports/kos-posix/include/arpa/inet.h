#ifndef ARPA_INET_H
#define ARPA_INET_H

#include <stdint.h>

/* Stub: host/network byte order only (no inet_addr / inet_ntop yet). */
static inline uint16_t htons(uint16_t hostshort)
{
    return (uint16_t)((hostshort >> 8) | (hostshort << 8));
}

static inline uint16_t ntohs(uint16_t netshort)
{
    return htons(netshort);
}

static inline uint32_t htonl(uint32_t hostlong)
{
    return ((hostlong & 0xFFu) << 24) | ((hostlong & 0xFF00u) << 8)
         | ((hostlong & 0xFF0000u) >> 8) | ((hostlong & 0xFF000000u) >> 24);
}

static inline uint32_t ntohl(uint32_t netlong)
{
    return htonl(netlong);
}

#endif /* ARPA_INET_H */