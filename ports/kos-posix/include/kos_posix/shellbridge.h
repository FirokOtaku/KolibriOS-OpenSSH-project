/*
 * P2-2: bridge an SSH interactive session to the real /sys/shell.
 * The console.obj shim (ports/kos-console-shim) redirects the shell's
 * console I/O to the shared memory area "KOSSSHCON".
 */
#ifndef KOS_POSIX_SHELLBRIDGE_H
#define KOS_POSIX_SHELLBRIDGE_H

void kos_shellbridge_interactive(int cin_r, int cout_w, int cerr_w,
    const char *shell_bin);

#endif
