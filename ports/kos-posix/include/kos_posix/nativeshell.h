/*
 * KolibriOS Shell command engine for OpenSSH sessions (P2-2).
 *
 * Stock /sys/shell (Shell 0.8.4) drives I/O through console.obj and cannot
 * export stdin/stdout to SSH pipes. This module hosts the same command set
 * and prompt semantics inside the session worker, with I/O on kos pipes.
 * Builtin "shell" still launches the GUI /sys/shell binary.
 */
#ifndef KOS_POSIX_NATIVESHELL_H
#define KOS_POSIX_NATIVESHELL_H

/* Run interactive Shell-compatible loop until exit/EOF. */
void kos_nativeshell_interactive(int cin_r, int cout_w, int cerr_w,
    const char *shell_bin);

#endif
