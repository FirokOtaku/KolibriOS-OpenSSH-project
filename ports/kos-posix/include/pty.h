/*
 * PTY stubs for KolibriOS — no kernel PTY. Master/slave are logical handles;
 * real I/O for SSH sessions will route through console/pipes (see kos_pty.c).
 */
#ifndef KOS_POSIX_PTY_H
#define KOS_POSIX_PTY_H

#include <sys/types.h>

int openpty(int *amaster, int *aslave, char *name, void *termp, void *winp);
void closepty(int master, int slave);

#endif /* KOS_POSIX_PTY_H */