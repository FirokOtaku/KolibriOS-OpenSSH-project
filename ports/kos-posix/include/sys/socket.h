/*
 * Minimal sys/socket.h for KolibriOS (syscall 75).
 * NOT POSIX-complete: no select/poll, limited errno, Kolibri sockaddr layout (18 bytes).
 */
#ifndef SYS_SOCKET_H
#define SYS_SOCKET_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include <netinet/in.h>

typedef uint32_t socklen_t;

/* Match third_party/kolibrios/programs/network.inc */
#define SOCK_STREAM 1
#define SOCK_DGRAM  2
#define SOCK_RAW    3

#define IPPROTO_IP   0
#define IPPROTO_TCP  6
#define IPPROTO_UDP  17

#define SOL_SOCKET   0xffff

/* Kolibri network.inc — SO_NONBLOCK is high bit, not POSIX O_NONBLOCK value */
#define SO_NONBLOCK  (1u << 31)
#define SO_ERROR     0x1007
#define SO_KEEPALIVE 0x0008

#ifndef PF_UNSPEC
#define PF_UNSPEC 0
#endif
#ifndef PF_INET
#define PF_INET AF_INET
#endif
#ifndef PF_UNIX
#define PF_UNIX 1
#endif
#ifndef AF_UNIX
#define AF_UNIX PF_UNIX
#endif

#define SO_REUSEADDR 0x0004
#define SO_SNDBUF    0x1001
#define SO_RCVBUF    0x1002
#ifndef SOMAXCONN
#define SOMAXCONN 128
#endif

#define MSG_PEEK     0x02
#define MSG_DONTWAIT 0x40

#define SHUT_RD   0
#define SHUT_WR   1
#define SHUT_RDWR 2

/*
 * Kolibri sockaddr_in is 18 bytes (sin_zero is 10 bytes in common asm examples).
 */
struct sockaddr_in {
    uint16_t sin_family;
    uint16_t sin_port;
    struct in_addr sin_addr;
    uint8_t  sin_zero[10];
};

struct sockaddr {
    uint16_t sa_family;
    char     sa_data[16];
};

#define KOS_SOCKADDR_IN_LEN 18

int socket(int domain, int type, int protocol);
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int listen(int sockfd, int backlog);
int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
ssize_t send(int sockfd, const void *buf, size_t len, int flags);
ssize_t recv(int sockfd, void *buf, size_t len, int flags);
int close(int sockfd);
int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen);
int getsockopt(int sockfd, int level, int optname, void *optval, socklen_t *optlen);
int getpeername(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int getsockname(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int shutdown(int sockfd, int how);
ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 struct sockaddr *src_addr, socklen_t *addrlen);
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen);
int socketpair(int domain, int type, int protocol, int sv[2]);

#endif /* SYS_SOCKET_H */