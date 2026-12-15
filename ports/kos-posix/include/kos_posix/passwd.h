#ifndef KOS_POSIX_PASSWD_H
#define KOS_POSIX_PASSWD_H

/* Returns canonical name on success, NULL on failure. */
const char *kos_passwd_check(const char *name, const char *password);

#endif /* KOS_POSIX_PASSWD_H */