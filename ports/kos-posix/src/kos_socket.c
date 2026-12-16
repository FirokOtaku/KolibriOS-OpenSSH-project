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
/*
 * Kolibri kernel socket ids are small integers and collide with newlib file
 * fds. Map them into a high POSIX range so write(log_fd) is not stolen by
 * __wrap_write -> send() when log_fd equals a kernel socket id.
 */
#define KOS_SOCKFD_BASE 32

static bool kos_sock_nb[KOS_SOCK_META_SLOTS];
static bool kos_sock_alive[KOS_SOCK_META_SLOTS];
static struct sockaddr_in kos_sock_peer[KOS_SOCK_META_SLOTS];
static bool kos_sock_peer_valid[KOS_SOCK_META_SLOTS];

static int kos_sock_kern_to_posix(int kfd)
{
    if (kfd < 0)
        return kfd;
    return kfd + KOS_SOCKFD_BASE;
}

static int kos_sock_posix_to_kern(int pfd)
{
    int kfd = pfd - KOS_SOCKFD_BASE;
    if (kfd < 0 || kfd >= KOS_SOCK_META_SLOTS)
        return -1;
    return kfd;
}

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

static void kos_sock_track_open(int kfd)
{
    if (kfd >= 0 && kfd < KOS_SOCK_META_SLOTS) {
        kos_sock_nb[kfd] = false;
        kos_sock_alive[kfd] = true;
        kos_sock_peer_valid[kfd] = false;
        memset(&kos_sock_peer[kfd], 0, sizeof(kos_sock_peer[kfd]));
    }
}

static void kos_sock_track_close(int kfd)
{
    if (kfd >= 0 && kfd < KOS_SOCK_META_SLOTS) {
        kos_sock_nb[kfd] = false;
        kos_sock_alive[kfd] = false;
        kos_sock_peer_valid[kfd] = false;
    }
}

bool kos_sock_is_socket(int sockfd)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (kfd < 0)
        return false;
    return kos_sock_alive[kfd];
}

bool kos_sock_is_nonblock(int sockfd)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (kfd < 0)
        return false;
    return kos_sock_nb[kfd];
}

void kos_sock_set_nonblock_flag(int sockfd, bool on)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (kfd >= 0)
        kos_sock_nb[kfd] = on;
}

static int kos_apply_nb_flags(int sockfd, int flags)
{
    if (kos_sock_is_nonblock(sockfd))
        return flags | MSG_DONTWAIT;
    return flags;
}

int socket(int domain, int type, int protocol)
{
    int kfd = kos_sys75(KOS_SOCK_OP_SOCKET, domain, type, protocol, 0);
    if (kfd < 0) {
        kos_sock_set_errno_from_ret(kfd);
        return -1;
    }
    kos_sock_track_open(kfd);
    return kos_sock_kern_to_posix(kfd);
}

/* Real Kolibri socket close; POSIX close() is __wrap_close in kos_sock_io.c */
int kos_sock_close(int sockfd)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    int ret;
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    ret = kos_sys75(KOS_SOCK_OP_CLOSE, kfd, 0, 0, 0);
    kos_sock_track_close(kfd);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!addr) {
        errno = EFAULT;
        return -1;
    }
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    if (addrlen == 0)
        addrlen = KOS_SOCKADDR_IN_LEN;
    int ret = kos_sys75(KOS_SOCK_OP_BIND, kfd, (int)(intptr_t)addr, (int)addrlen, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int listen(int sockfd, int backlog)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    int ret;
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    ret = kos_sys75(KOS_SOCK_OP_LISTEN, kfd, backlog, 0, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    return 0;
}

int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    socklen_t len = addrlen && *addrlen ? *addrlen : KOS_SOCKADDR_IN_LEN;
    int ret;
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    ret = kos_sys75(KOS_SOCK_OP_ACCEPT, kfd, (int)(intptr_t)addr, (int)len, 0);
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
    return kos_sock_kern_to_posix(ret);
}

int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!addr) {
        errno = EFAULT;
        return -1;
    }
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    if (addrlen == 0)
        addrlen = KOS_SOCKADDR_IN_LEN;
    int ret =
        kos_sys75(KOS_SOCK_OP_CONNECT, kfd, (int)(intptr_t)addr, (int)addrlen, 0);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    if (addrlen >= sizeof(struct sockaddr_in)) {
        memcpy(&kos_sock_peer[kfd], addr, sizeof(struct sockaddr_in));
        kos_sock_peer_valid[kfd] = true;
    }
    return 0;
}

ssize_t send(int sockfd, const void *buf, size_t len, int flags)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!buf && len > 0) {
        errno = EFAULT;
        return -1;
    }
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    flags = kos_apply_nb_flags(sockfd, flags);
    int ret = kos_sys75(KOS_SOCK_OP_SEND, kfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        if ((flags & MSG_DONTWAIT) && errno == ENOBUFS)
            errno = EWOULDBLOCK;
        return -1;
    }
    return (ssize_t)ret;
}

ssize_t recv(int sockfd, void *buf, size_t len, int flags)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!buf && len > 0) {
        errno = EFAULT;
        return -1;
    }
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }
    flags = kos_apply_nb_flags(sockfd, flags);
    int ret = kos_sys75(KOS_SOCK_OP_RECV, kfd, (int)(intptr_t)buf, (int)len, flags);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        /* Nonblocking empty/transient: Kolibri may return ENOBUFS(1) instead of EWOULDBLOCK(6). */
        if ((flags & MSG_DONTWAIT) && errno == ENOBUFS)
            errno = EWOULDBLOCK;
        return -1;
    }
    return (ssize_t)ret;
}

int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!optval || optlen < sizeof(int)) {
        errno = EINVAL;
        return -1;
    }
    if (kfd < 0) {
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
        (optname == SO_REUSEADDR || optname == SO_KEEPALIVE ||
         optname == SO_SNDBUF || optname == SO_RCVBUF))
        return 0;

    int ret = kos_sys75(KOS_SOCK_OP_SETSOCKOPT, kfd, level, optname, (int)(intptr_t)optval);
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
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!optval || !optlen || *optlen < sizeof(int)) {
        errno = EINVAL;
        return -1;
    }
    if (kfd < 0) {
        errno = EINVAL;
        return -1;
    }

    if (level == SOL_SOCKET && optname == SO_NONBLOCK) {
        int v = kos_sock_is_nonblock(sockfd) ? (int)SO_NONBLOCK : 0;
        memcpy(optval, &v, sizeof(int));
        *optlen = sizeof(int);
        return 0;
    }

    int ret = kos_sys75(KOS_SOCK_OP_GETSOCKOPT, kfd, level, optname, (int)(intptr_t)optval);
    if (ret < 0) {
        kos_sock_set_errno_from_ret(ret);
        return -1;
    }
    *optlen = sizeof(int);
    return 0;
}

int getpeername(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    int kfd = kos_sock_posix_to_kern(sockfd);
    if (!addr || !addrlen || *addrlen < sizeof(struct sockaddr_in)) {
        errno = EINVAL;
        return -1;
    }
    if (kfd < 0 || !kos_sock_alive[kfd] || !kos_sock_peer_valid[kfd]) {
        errno = ENOTCONN;
        return -1;
    }
    memcpy(addr, &kos_sock_peer[kfd], sizeof(struct sockaddr_in));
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
