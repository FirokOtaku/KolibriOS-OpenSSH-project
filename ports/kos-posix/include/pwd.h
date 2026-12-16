#ifndef KOS_POSIX_PWD_H
#define KOS_POSIX_PWD_H

#include <stddef.h>
#include <sys/types.h>

struct passwd {
    char *pw_name;
    char *pw_passwd;
    uid_t pw_uid;
    gid_t pw_gid;
    char *pw_dir;
    char *pw_shell;
};

struct passwd *getpwnam(const char *name);
struct passwd *getpwuid(uid_t uid);
void setpwent(void);
void endpwent(void);
struct passwd *getpwent(void);

/* Kolibri fixed-password check (P2-1). */
const char *kos_passwd_check(const char *name, const char *password);

#endif /* KOS_POSIX_PWD_H */