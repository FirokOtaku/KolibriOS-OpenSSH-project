/* KolibriOS OpenSSH stdio helpers */
#ifndef KOS_POSIX_STDIO_CONSOLE_H
#define KOS_POSIX_STDIO_CONSOLE_H

void kos_mirror_stderr_to_console(void);
int kos_open_devnull(void);

#endif
