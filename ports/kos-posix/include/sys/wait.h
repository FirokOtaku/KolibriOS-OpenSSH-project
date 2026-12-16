#ifndef KOS_POSIX_SYS_WAIT_H
#define KOS_POSIX_SYS_WAIT_H

#include <sys/types.h>

#define WNOHANG 1
#define WUNTRACED 2

#define WIFEXITED(st) (((st) & 0xff) == 0)
#define WEXITSTATUS(st) (((st) >> 8) & 0xff)
#define WIFSIGNALED(st) (((st) & 0x7f) != 0 && ((st) & 0x7f) != 0x7f)
#define WTERMSIG(st) ((st) & 0x7f)

pid_t waitpid(pid_t pid, int *status, int options);

#endif