/*
 * Fork-less SSH session helpers for KolibriOS (P2-2).
 */
#ifndef KOS_POSIX_SESSION_H
#define KOS_POSIX_SESSION_H

#include <sys/types.h>

struct passwd;

/* Allocate a virtual child pid; worker later calls kos_session_child_exit. */
pid_t kos_session_alloc_pid(void);

/* Mark virtual child exited (status is waitpid-style, e.g. code<<8). */
void kos_session_child_exit(pid_t pid, int status);

/* Nonblocking wait used by waitpid(). Returns pid, 0 (WNOHANG), or -1. */
pid_t kos_session_wait(pid_t pid, int *status, int options);

/*
 * Optional embedded SFTP runner (registered by OpenSSH sshd).
 * Called from the session worker when command starts with "internal-sftp".
 * Returns process exit code (0 = success).
 */
typedef int (*kos_sftp_runner_fn)(int cin_r, int cout_w, int cerr_w,
    const char *command, struct passwd *pw);
void kos_session_register_sftp(kos_sftp_runner_fn fn);
void kos_session_set_sftp_pw(struct passwd *pw);

/*
 * Start session worker.
 * Child ends: cin_r, cout_w, cerr_w (worker closes them when done).
 * Parent keeps cin_w, cout_r, cerr_r for channel_set_fds.
 * command==NULL means interactive shell.
 * Returns virtual pid, or -1 on failure.
 */
pid_t kos_session_start(int cin_r, int cout_w, int cerr_w,
    const char *command, const char *shell_path);

#endif /* KOS_POSIX_SESSION_H */
