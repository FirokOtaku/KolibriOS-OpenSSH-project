/*
 * KolibriOS extensions + newlib unistd (read, close, etc.).
 */
#ifndef KOS_POSIX_UNISTD_H
#define KOS_POSIX_UNISTD_H

#include_next <unistd.h>

#include <sys/types.h>

pid_t getpid(void);
uid_t getuid(void);
uid_t geteuid(void);
gid_t getgid(void);
gid_t getegid(void);

int setuid(uid_t uid);
int setgid(uid_t gid);

pid_t fork(void);
pid_t setsid(void);
unsigned int sleep(unsigned int seconds);

#endif /* KOS_POSIX_UNISTD_H */