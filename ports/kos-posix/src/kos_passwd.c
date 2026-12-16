/*
 * Static password table (P0-3: fixed credentials for first sshd MVP).
 * Plaintext for development only — document in deployment guide.
 */
#include <string.h>

#include <kos_posix/paths.h>
#include <pwd.h>
#include <sys/types.h>

static struct passwd kos_builtin_users[] = {
    {
        .pw_name = "kos",
        .pw_passwd = "kolibri",
        .pw_uid = 1000,
        .pw_gid = 1000,
        .pw_dir = "/home/kos",
        .pw_shell = KOS_PATH_DEFAULT_SHELL,
    },
    {
        .pw_name = "root",
        .pw_passwd = "root",
        .pw_uid = 0,
        .pw_gid = 0,
        .pw_dir = "/root",
        .pw_shell = KOS_PATH_DEFAULT_SHELL,
    },
};

/* Last authenticated identity (sshd stubs can set after password check). */
static uid_t kos_current_uid = 1000;
static gid_t kos_current_gid = 1000;

struct passwd *getpwnam(const char *name)
{
    unsigned i;

    if (!name)
        return NULL;
    for (i = 0; i < sizeof(kos_builtin_users) / sizeof(kos_builtin_users[0]); i++) {
        if (strcmp(kos_builtin_users[i].pw_name, name) == 0)
            return &kos_builtin_users[i];
    }
    return NULL;
}

struct passwd *getpwuid(uid_t uid)
{
    unsigned i;

    for (i = 0; i < sizeof(kos_builtin_users) / sizeof(kos_builtin_users[0]); i++) {
        if (kos_builtin_users[i].pw_uid == uid)
            return &kos_builtin_users[i];
    }
    return NULL;
}

const char *kos_passwd_check(const char *name, const char *password)
{
    struct passwd *pw;

    if (!name || !password)
        return NULL;
    pw = getpwnam(name);
    if (!pw)
        return NULL;
    if (strcmp(pw->pw_passwd, password) != 0)
        return NULL;
    kos_current_uid = pw->pw_uid;
    kos_current_gid = pw->pw_gid;
    return pw->pw_name;
}

uid_t getuid(void)
{
    return kos_current_uid;
}

uid_t geteuid(void)
{
    return kos_current_uid;
}

gid_t getgid(void)
{
    return kos_current_gid;
}

gid_t getegid(void)
{
    return kos_current_gid;
}

int setuid(uid_t uid)
{
    if (!getpwuid(uid))
        return -1;
    kos_current_uid = uid;
    return 0;
}

int setgid(gid_t gid)
{
    kos_current_gid = gid;
    return 0;
}

int seteuid(uid_t uid)
{
    return setuid(uid);
}

int setegid(gid_t gid)
{
    return setgid(gid);
}
void setpwent(void)
{
}

void endpwent(void)
{
}

struct passwd *getpwent(void)
{
    return NULL;
}
