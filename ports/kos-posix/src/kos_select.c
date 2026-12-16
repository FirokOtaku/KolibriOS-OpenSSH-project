/*
 * select/poll simulation: syscall 40 (EVM_STACK) + syscall 23 (wait timeout).
 * Only Kolibri socket fds are supported for readability probes.
 */
#include <stdint.h>

#include <kos_posix/sock.h>
#include <kos_posix/pipe.h>
#include <poll.h>
#include <sys/errno.h>
#include <sys/ksys.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>

static int kos_timeval_to_ms(const struct timeval *tv)
{
    if (!tv)
        return -1;
    return (int)(tv->tv_sec * 1000L + tv->tv_usec / 1000L);
}

static int kos_fd_readable(int fd)
{
    char probe;
    ssize_t n;

    if (kos_pipe_is_pipe(fd))
        return kos_pipe_readable(fd) ? 1 : 0;

    if (!kos_sock_is_socket(fd)) {
        /*
         * Regular files/console: treat as readable so channel stdin EOF
         * (empty null file) and file sinks participate in poll.
         */
        return 1;
    }

    n = recv(fd, &probe, 1, MSG_PEEK | MSG_DONTWAIT);
    if (n > 0)
        return 1;
    if (n == 0)
        return 1;
    if (errno == EWOULDBLOCK)
        return 0;
    return 0;
}

static int kos_fd_writable(int fd)
{
    if (kos_pipe_is_pipe(fd))
        return kos_pipe_writable(fd) ? 1 : 0;
    /*
     * Non-sockets (regular files such as the ssh client stdout/stderr
     * sink files, console): always writable. Returning 0 here meant the
     * channel output fd was never reported POLLOUT, so remote command
     * output was never written to the sink and the client never finished.
     */
    if (!kos_sock_is_socket(fd))
        return 1;
    /* Kolibri TCP stack has no documented writable poll; assume ready when connected. */
    return 1;
}

static int kos_scan_sets(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds)
{
    int fd;
    int count = 0;

    for (fd = 0; fd < nfds && fd < FD_SETSIZE; fd++) {
        if (readfds && FD_ISSET(fd, readfds)) {
            if (!kos_fd_readable(fd)) {
                FD_CLR(fd, readfds);
            } else {
                count++;
            }
        }
        if (writefds && FD_ISSET(fd, writefds)) {
            if (!kos_fd_writable(fd)) {
                FD_CLR(fd, writefds);
            } else {
                count++;
            }
        }
        if (exceptfds && FD_ISSET(fd, exceptfds)) {
            FD_CLR(fd, exceptfds);
        }
    }
    return count;
}

int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout)
{
    int deadline_ms;
    int waited = 0;
    int ready;
    fd_set rsave;
    fd_set wsave;
    fd_set xsave;
    int has_work = 0;
    int fd;

    if (nfds <= 0) {
        errno = EINVAL;
        return -1;
    }

    for (fd = 0; fd < nfds && fd < FD_SETSIZE; fd++) {
        if ((readfds && FD_ISSET(fd, readfds)) || (writefds && FD_ISSET(fd, writefds)) ||
            (exceptfds && FD_ISSET(fd, exceptfds))) {
            has_work = 1;
            break;
        }
    }
    if (!has_work)
        return 0;

    if (readfds)
        rsave = *readfds;
    if (writefds)
        wsave = *writefds;
    if (exceptfds)
        xsave = *exceptfds;

    deadline_ms = kos_timeval_to_ms(timeout);
    _ksys_set_event_mask((uint32_t)KSYS_EVM_STACK);

    for (;;) {
        if (readfds)
            *readfds = rsave;
        if (writefds)
            *writefds = wsave;
        if (exceptfds)
            *exceptfds = xsave;

        ready = kos_scan_sets(nfds, readfds, writefds, exceptfds);
        if (ready > 0)
            return ready;

        if (deadline_ms >= 0 && waited >= deadline_ms)
            return 0;

        {
            uint32_t step = 100u;
            if (deadline_ms >= 0) {
                int remain = deadline_ms - waited;
                if (remain <= 0)
                    return 0;
                if ((int)step > remain)
                    step = (uint32_t)remain;
            }
            (void)_ksys_wait_event_timeout(step);
            if (deadline_ms >= 0)
                waited += (int)step;
        }
    }
}

int poll(struct pollfd *fds, unsigned int nfds, int timeout_ms)
{
    unsigned int i;
    fd_set rfds;
    fd_set wfds;
    int nfds_hi = 0;
    struct timeval tv;
    struct timeval *tvp = NULL;
    int n;

    if (!fds)
        return -1;

    FD_ZERO(&rfds);
    FD_ZERO(&wfds);

    for (i = 0; i < nfds; i++) {
        fds[i].revents = 0;
        if (fds[i].fd < 0) {
            fds[i].revents = POLLNVAL;
            continue;
        }
        if ((unsigned int)fds[i].fd >= FD_SETSIZE)
            continue;
        if (fds[i].events & POLLIN)
            FD_SET(fds[i].fd, &rfds);
        if (fds[i].events & POLLOUT)
            FD_SET(fds[i].fd, &wfds);
        if (fds[i].fd + 1 > nfds_hi)
            nfds_hi = fds[i].fd + 1;
    }

    if (timeout_ms >= 0) {
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        tvp = &tv;
    }

    n = select(nfds_hi, &rfds, &wfds, NULL, tvp);
    if (n < 0)
        return -1;
    if (n == 0)
        return 0;

    for (i = 0; i < nfds; i++) {
        if (fds[i].fd < 0)
            continue;
        if (FD_ISSET(fds[i].fd, &rfds))
            fds[i].revents |= POLLIN;
        if (FD_ISSET(fds[i].fd, &wfds))
            fds[i].revents |= POLLOUT;
    }
    return n;
}

int ppoll(struct pollfd *fds, unsigned int nfds, const struct timespec *timeout,
    const void *sigmask)
{
    int ms = -1;

    (void)sigmask;
    if (timeout)
        ms = (int)(timeout->tv_sec * 1000 + timeout->tv_nsec / 1000000);
    return poll(fds, nfds, ms);
}
