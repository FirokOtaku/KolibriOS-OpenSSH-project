/*
 * KolibriOS socket API via int 0x40 / function 75 (sub-operations 0..10).
 * Register layout matches programs/macros.inc mcall convention.
 */
#include <stdint.h>
#include <sys/socket.h>
#include <sys/errno.h>

int errno;

#define KOS_SYS_SOCKET 75

#define KOS_SOCK_OP_SOCKET     0
#define KOS_SOCK_OP_CLOSE      1
#define KOS_SOCK_OP_BIND       2
#define KOS_SOCK_OP_LISTEN     3
#define KOS_SOCK_OP_CONNECT    4
#define KOS_SOCK_OP_ACCEPT     5
#define KOS_SOCK_OP_SEND       6
#define KOS_SOCK_OP_RECV       7

static inline int kos_sys75(int op, int ecx_val, int edx_val, int esi_val, int edi_val)
{
    int ret;
    __asm__ __volatile__(
        "int $0x40"
        : "=a"(ret)
        : "a"(KOS_SYS_SOCKET), "b"(op), "c"(ecx_val), "d"(edx_val), "S"(esi_val),
          "D"(edi_val)
        : "memory");
    return ret;
}

static void kos_sock_set_errno(int ret)
{
    /* Kernel convention in asm demos: -1 on failure; positive code sometimes returned. */
    if (ret >= 0)
        return;
    errno = EINVAL;
    if (ret == -1)
        errno = EOPNOTSUPP;
}

int socket(int domain, int type, int protocol)
{
    int fd = kos_sys75(KOS_SOCK_OP_SOCKET, domain, type, protocol, 0);
    if (fd < 0) {
        kos_sock_set_errno(fd);
        return -1;
    }
    return fd;
}

int close(int sockfd)
{
    int ret = kos_sys75(KOS_SOCK_OP_CLOSE, sockfd, 0, 0, 0);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return 0;
}

int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    if (!addr) {
        errno = EFAULT;
        return -1;
    }
    if (addrlen == 0)
        addrlen = KOS_SOCKADDR_IN_LEN;
    int ret = kos_sys75(KOS_SOCK_OP_BIND, sockfd, (int)(intptr_t)addr, (int)addrlen, 0);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return 0;
}

int listen(int sockfd, int backlog)
{
    int ret = kos_sys75(KOS_SOCK_OP_LISTEN, sockfd, backlog, 0, 0);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return 0;
}

int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    socklen_t len = addrlen && *addrlen ? *addrlen : KOS_SOCKADDR_IN_LEN;
    int ret = kos_sys75(KOS_SOCK_OP_ACCEPT, sockfd, (int)(intptr_t)addr, (int)len, 0);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    if (addrlen)
        *addrlen = len;
    return ret;
}

int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    if (!addr) {
        errno = EFAULT;
        return -1;
    }
    if (addrlen == 0)
        addrlen = KOS_SOCKADDR_IN_LEN;
    int ret = kos_sys75(KOS_SOCK_OP_CONNECT, sockfd, (int)(intptr_t)addr, (int)addrlen, 0);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return 0;
}

ssize_t send(int sockfd, const void *buf, size_t len, int flags)
{
    if (!buf && len > 0) {
        errno = EFAULT;
        return -1;
    }
    int ret = kos_sys75(KOS_SOCK_OP_SEND, sockfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return (ssize_t)ret;
}

ssize_t recv(int sockfd, void *buf, size_t len, int flags)
{
    if (!buf && len > 0) {
        errno = EFAULT;
        return -1;
    }
    int ret = kos_sys75(KOS_SOCK_OP_RECV, sockfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno(ret);
        return -1;
    }
    return (ssize_t)ret;
}