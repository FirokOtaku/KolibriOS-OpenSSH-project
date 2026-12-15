#include <stdarg.h>

#include <fcntl.h>
#include <kos_posix/sock.h>
#include <sys/errno.h>
#include <sys/socket.h>

int fcntl(int fd, int cmd, ...)
{
    va_list ap;
    int arg;

    va_start(ap, cmd);
    arg = va_arg(ap, int);
    va_end(ap);

    switch (cmd) {
    case F_GETFL: {
        int nb = kos_sock_is_nonblock(fd) ? O_NONBLOCK : 0;
        return O_RDONLY | nb;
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