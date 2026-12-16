#ifndef NETINET_IN_H
#define NETINET_IN_H

#include <stdint.h>

/* Kolibri uses AF_INET4 = 2 in network.inc */
#ifndef AF_UNSPEC
#define AF_UNSPEC 0
#endif
#ifndef AF_INET
#define AF_INET 2
#endif
#ifndef AF_UNIX
#define AF_UNIX 1
#endif
#ifndef AF_INET6
#define AF_INET6 10
#endif

#define INADDR_ANY 0u
#define INADDR_LOOPBACK 0x7f000001u
#define IN_LOOPBACKNET 127
#ifndef IPPORT_RESERVED
#define IPPORT_RESERVED 1024
#endif

struct in_addr {
    uint32_t s_addr;
};

typedef uint32_t in_addr_t;

/* Stub IPv6 types so LibreSSL BIO compiles; Kolibri networking is IPv4-first. */
struct in6_addr {
    uint8_t s6_addr[16];
};

struct sockaddr_in6 {
    uint16_t sin6_family;
    uint16_t sin6_port;
    uint32_t sin6_flowinfo;
    struct in6_addr sin6_addr;
    uint32_t sin6_scope_id;
};

#endif /* NETINET_IN_H */
