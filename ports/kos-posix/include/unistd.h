/*
 * KolibriOS extensions + newlib unistd (read, close, etc.).
 */
#ifndef KOS_POSIX_UNISTD_H
#define KOS_POSIX_UNISTD_H

#include_next <unistd.h>

#include <sys/types.h>

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

pid_t getpid(void);
pid_t getpgrp(void);
uid_t getuid(void);
uid_t geteuid(void);
gid_t getgid(void);
gid_t getegid(void);

int setuid(uid_t uid);
int setgid(gid_t gid);
int seteuid(uid_t uid);
int setegid(gid_t gid);

pid_t getppid(void);
int gethostname(char *name, size_t len);
mode_t umask(mode_t cmask);
int pipe(int pfd[2]);
int dup(int fd);
int dup2(int oldfd, int newfd);
int daemon(int nochdir, int noclose);

pid_t fork(void);
pid_t setsid(void);
unsigned int sleep(unsigned int seconds);

#endif /* KOS_POSIX_UNISTD_H */