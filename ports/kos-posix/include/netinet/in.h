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
#define IN_LOOPBACKNET 127
#ifndef IPPORT_RESERVED
#define IPPORT_RESERVED 1024
#endif

struct in_addr {
    uint32_t s_addr;
};

#endif /* NETINET_IN_H */