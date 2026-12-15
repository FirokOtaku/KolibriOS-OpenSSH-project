/*
 * PTY placeholder: no kernel pseudo-tty on KolibriOS.
 * P2-2 will wire master/slave I/O to console or pipes feeding /sys/cmd.
 */
#include <pty.h>
#include <sys/errno.h>

static int kos_pty_alloc_handles(int *master, int *slave)
{
    static int next_pty = 200;
    if (!master || !slave) {
        errno = EINVAL;
        return -1;
    }
    *master = next_pty++;
    *slave = next_pty++;
    return 0;
}

int openpty(int *amaster, int *aslave, char *name, void *termp, void *winp)
{
    (void)termp;
    (void)winp;
    if (kos_pty_alloc_handles(amaster, aslave) < 0)
        return -1;
    if (name) {
        /* Not a real /dev/pts path — marker for OpenSSH integration. */
        name[0] = 'k';
        name[1] = 'p';
        name[2] = 't';
        name[3] = 'y';
        name[4] = '\0';
    }
    return 0;
}

void closepty(int master, int slave)
{
    (void)master;
    (void)slave;
}