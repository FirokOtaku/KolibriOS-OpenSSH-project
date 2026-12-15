/*
 * Subset of unistd.h for OpenSSH on KolibriOS (not full POSIX).
 */
#ifndef KOS_POSIX_UNISTD_H
#define KOS_POSIX_UNISTD_H

#include <sys/types.h>

pid_t getpid(void);
uid_t getuid(void);
uid_t geteuid(void);
gid_t getgid(void);
gid_t getegid(void);

int setuid(uid_t uid);
int setgid(uid_t gid);

pid_t fork(void);
unsigned int sleep(unsigned int seconds);

#endif /* KOS_POSIX_UNISTD_H */