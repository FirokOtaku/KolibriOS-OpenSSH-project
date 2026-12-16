/*
 * KolibriOS socket API via int 0x40 / function 75 (sub-operations 0..10).
 * Register layout matches programs/macros.inc mcall convention.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <kos_posix/sock.h>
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
#define KOS_SOCK_OP_SETSOCKOPT 8
#define KOS_SOCK_OP_GETSOCKOPT 9

#define KOS_SOCK_META_SLOTS 64

static bool kos_sock_nb[KOS_SOCK_META_SLOTS];
static bool kos_sock_alive[KOS_SOCK_META_SLOTS];
static struct sockaddr_in kos_sock_peer[KOS_SOCK_META_SLOTS];
static bool kos_sock_peer_valid[KOS_SOCK_META_SLOTS];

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

static int kos_kerr_to_errno(int kerr)
{
    if (kerr >= 0)
        return 0;
    /* network.inc Kolibri socket error codes */
    switch (-kerr) {
    case 1:
        return ENOBUFS;
    case 2:
        return EINPROGRESS;
    case 4:
        return EOPNOTSUPP;
    case 6:
        return EWOULDBLOCK;
    case 9:
        return ENOTCONN;
    case 10:
        return EBUSY;
    case 11:
        return EINVAL;
    case 12:
        return EMSGSIZE;
    case 18:
        return ENOMEM;
    case 20:
        return EADDRINUSE;
    case 52:
        return ECONNRESET;
    case 60:
        return ETIMEDOUT;
    case 61:
        return ECONNREFUSED;
    default:
        break;
    }
    if (kerr == -1)
        return EOPNOTSUPP;
    return EINVAL;
}

static void kos_sock_set_errno_from_ret(int ret)
{
    if (ret >= 0)
        return;
    errno = kos_kerr_to_errno(ret);
}

static void kos_sock_track_open(int fd)
{
    if (fd >= 0 && fd < KOS_SOCK_META_SLOTS) {
        kos_sock_nb[fd] = false;
        kos_sock_alive[fd] = true;
        kos_sock_peer_valid[fd] = false;
        memset(&kos_sock_peer[fd], 0, sizeof(kos_sock_peer[fd]));
    }
}

static void kos_sock_track_close(int fd)
{
    if (fd >= 0 && fd < KOS_SOCK_META_SLOTS) {
        kos_sock_nb[fd] = false;
        kos_sock_alive[fd] = false;
        kos_sock_peer_valid[fd] = false;
    }
}

bool kos_sock_is_socket(int sockfd)
{
    if (sockfd < 0 || sockfd >= KOS_SOCK_META_SLOTS)
        return false;
    return kos_sock_alive[sockfd];
}

bool kos_sock_is_nonblock(int sockfd)
{
    if (sockfd < 0 || sockfd >= KOS_SOCK_META_SLOTS)
        return false;
    return kos_sock_nb[sockfd];
}

void kos_sock_set_nonblock_flag(int sockfd, bool on)
{
    if (sockfd >= 0 && sockfd < KOS_SOCK_META_SLOTS)
        kos_sock_nb[sockfd] = on;
}

static int kos_apply_nb_flags(int sockfd, int flags)
{
    if (kos_sock_is_nonblock(sockfd))
        return flags | MSG_DONTWAIT;
    return flags;
}

int socket(int domain, int type, int protocol)
{
    int fd = kos_sys75(KOS_SOCK_OP_SOCKET, domain, type, protocol, 0);
    if (fd < 0) {
        kos_sock_set_errno_from_ret(fd);
        return -1;
    }
    kos_sock_track_open(fd);
    return fd;
}

/* Real Kolibri socket close; POSIX close() is __wrap_close in kos_sock_io.c */
int kos_sock_close(int sockfd)
{
    int ret = kos_sys75(KOS_SOCK_OP_CLOSE, sockfd, 0, 0, 0);
    kos_sock_track_close(sockfd);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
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
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int listen(int sockfd, int backlog)
{
    int ret = kos_sys75(KOS_SOCK_OP_LISTEN, sockfd, backlog, 0, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    socklen_t len = addrlen && *addrlen ? *addrlen : KOS_SOCKADDR_IN_LEN;
    int ret = kos_sys75(KOS_SOCK_OP_ACCEPT, sockfd, (int)(intptr_t)addr, (int)len, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    kos_sock_track_open(ret);
    if (addr && addrlen && *addrlen >= sizeof(struct sockaddr_in) &&
        ret >= 0 && ret < KOS_SOCK_META_SLOTS) {
        memcpy(&kos_sock_peer[ret], addr, sizeof(struct sockaddr_in));
        kos_sock_peer_valid[ret] = true;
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
    int ret =
        kos_sys75(KOS_SOCK_OP_CONNECT, sockfd, (int)(intptr_t)addr, (int)addrlen, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    if (sockfd >= 0 && sockfd < KOS_SOCK_META_SLOTS &&
        addrlen >= sizeof(struct sockaddr_in)) {
        memcpy(&kos_sock_peer[sockfd], addr, sizeof(struct sockaddr_in));
        kos_sock_peer_valid[sockfd] = true;
    }
    return 0;
}

ssize_t send(int sockfd, const void *buf, size_t len, int flags)
{
    if (!buf && len > 0) {
        errno = EFAULT;
        return -1;
    }
    flags = kos_apply_nb_flags(sockfd, flags);
    int ret = kos_sys75(KOS_SOCK_OP_SEND, sockfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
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
    flags = kos_apply_nb_flags(sockfd, flags);
    int ret = kos_sys75(KOS_SOCK_OP_RECV, sockfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return (ssize_t)ret;
}

int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen)
{
    if (!optval || optlen < sizeof(int)) {
        errno = EINVAL;
        return -1;
    }

    if (level == SOL_SOCKET && optname == SO_NONBLOCK) {
        int v = 0;
        memcpy(&v, optval, sizeof(int));
        kos_sock_set_nonblock_flag(sockfd, v != 0);
    }
    /* Soft-succeed options the Kolibri stack may reject but OpenSSH expects. */
    if (level == SOL_SOCKET &&
        (optname == SO_REUSEADDR || optname == SO_KEEPALIVE))
        return 0;

    int ret = kos_sys75(KOS_SOCK_OP_SETSOCKOPT, sockfd, level, optname, (int)(intptr_t)optval);
    if (ret < 0) {
        if (level == SOL_SOCKET && optname == SO_NONBLOCK)
            return 0;
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int getsockopt(int sockfd, int level, int optname, void *optval, socklen_t *optlen)
{
    if (!optval || !optlen || *optlen < sizeof(int)) {
        errno = EINVAL;
        return -1;
    }

    if (level == SOL_SOCKET && optname == SO_NONBLOCK) {
        int v = kos_sock_is_nonblock(sockfd) ? (int)SO_NONBLOCK : 0;
        memcpy(optval, &v, sizeof(int));
        *optlen = sizeof(int);
        return 0;
    }

    int ret = kos_sys75(KOS_SOCK_OP_GETSOCKOPT, sockfd, level, optname, (int)(intptr_t)optval);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    *optlen = sizeof(int);
    return 0;
}

int getpeername(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    if (!addr || !addrlen || *addrlen < sizeof(struct sockaddr_in)) {
        errno = EINVAL;
        return -1;
    }
    if (!kos_sock_is_socket(sockfd) || !kos_sock_peer_valid[sockfd]) {
        errno = ENOTCONN;
        return -1;
    }
    memcpy(addr, &kos_sock_peer[sockfd], sizeof(struct sockaddr_in));
    *addrlen = sizeof(struct sockaddr_in);
    return 0;
}

ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 struct sockaddr *src_addr, socklen_t *addrlen)
{
    ssize_t n = recv(sockfd, buf, len, flags);
    if (n >= 0 && src_addr && addrlen)
        (void)getpeername(sockfd, src_addr, addrlen);
    return n;
}

ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen)
{
    (void)dest_addr;
    (void)addrlen;
    return send(sockfd, buf, len, flags);
}
