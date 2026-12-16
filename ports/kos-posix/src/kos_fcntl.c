#include <stdarg.h>

#include <fcntl.h>
#include <kos_posix/sock.h>
#include <kos_posix/pipe.h>
#include <sys/errno.h>
#include <sys/socket.h>

int fcntl(int fd, int cmd, ...)
{
    va_list ap;
    int arg;

    va_start(ap, cmd);
    arg = va_arg(ap, int);
    va_end(ap);

    /* Only sockets have meaningful F_GETFL/F_SETFL here.
     * Calling setsockopt on console/file fds (e.g. after stub dup returns
     * the same stdout fd for a channel) can confuse the Kolibri stack.
     */
    if (kos_pipe_is_pipe(fd))
        return kos_pipe_fcntl(fd, cmd, arg);

    if (!kos_sock_is_socket(fd)) {
        switch (cmd) {
        case F_GETFL:
            return O_RDWR;
        case F_SETFL:
            return 0;
        default:
            errno = EINVAL;
            return -1;
        }
    }

    switch (cmd) {
    case F_GETFL: {
        int nb = kos_sock_is_nonblock(fd) ? O_NONBLOCK : 0;
        return O_RDWR | nb;
    }
    case F_SETFL:
        if (arg & O_NONBLOCK) {
            int one = 1;
            return setsockopt(fd, SOL_SOCKET, SO_NONBLOCK, &one, sizeof(one));
        }
        {
            int zero = 0;
            return setsockopt(fd, SOL_SOCKET, SO_NONBLOCK, &zero, sizeof(zero));
        }
    default:
        errno = EINVAL;
        return -1;
    }
}
