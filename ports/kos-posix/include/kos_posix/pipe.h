/*
 * Userspace pipes for KolibriOS OpenSSH (nonblocking, select-friendly).
 * Kernel _ksys_posix_pipe2 is blocking-only (no O_NONBLOCK) so sshd's
 * single-process select loop cannot use it on the parent side.
 */
#ifndef KOS_POSIX_PIPE_H
#define KOS_POSIX_PIPE_H

#include <sys/types.h>
#include <stdbool.h>

/* Keep < FD_SETSIZE (128): sockets use 32..95. */
#define KOS_PIPEFD_BASE 96

bool kos_pipe_is_pipe(int fd);
bool kos_pipe_readable(int fd);
bool kos_pipe_writable(int fd);

ssize_t kos_pipe_read(int fd, void *buf, size_t n);
ssize_t kos_pipe_write(int fd, const void *buf, size_t n);
int kos_pipe_close(int fd);
int kos_pipe_fcntl(int fd, int cmd, int arg);

/* Blocking helpers for session worker threads (yield while waiting). */
ssize_t kos_pipe_read_wait(int fd, void *buf, size_t n);
ssize_t kos_pipe_write_wait(int fd, const void *buf, size_t n);

#endif /* KOS_POSIX_PIPE_H */
