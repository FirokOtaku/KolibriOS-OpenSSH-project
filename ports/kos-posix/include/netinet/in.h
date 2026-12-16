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

#define INADDR_ANY 0u

struct in_addr {
    uint32_t s_addr;
};

#endif /* NETINET_IN_H */