/*
 * Host-side Kolibri PE self-test for P1-1 kos-posix (entropy, passwd, socket opts).
 */
#include <stdint.h>
#include <string.h>

#include <kos_posix/entropy.h>
#include <kos_posix/log.h>
#include <kos_posix/passwd.h>
#include <pwd.h>
#include <sys/socket.h>

static void test_entropy(void)
{
    uint8_t buf[32];
    unsigned i;
    unsigned zero = 0;

    if (kos_entropy_bytes(buf, sizeof(buf)) != 0) {
        kos_log_line("kos_posix_test: entropy failed");
        return;
    }
    for (i = 0; i < sizeof(buf); i++)
        if (buf[i] == 0)
            zero++;
    kos_log_line(zero < sizeof(buf) ? "kos_posix_test: entropy ok" :
                                        "kos_posix_test: entropy suspicious");
}

static void test_passwd(void)
{
    struct passwd *pw;

    pw = getpwnam("kos");
    if (!pw || strcmp(pw->pw_shell, "/sys/cmd") != 0) {
        kos_log_line("kos_posix_test: getpwnam failed");
        return;
    }
    if (!kos_passwd_check("kos", "kolibri")) {
        kos_log_line("kos_posix_test: passwd check failed");
        return;
    }
    kos_log_line("kos_posix_test: passwd ok");
}

static void test_sock_nonblock(void)
{
    int fd;
    int one = 1;
    int fl;
    socklen_t olen = sizeof(fl);

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        kos_log_line("kos_posix_test: socket failed");
        return;
    }
    if (setsockopt(fd, SOL_SOCKET, SO_NONBLOCK, &one, sizeof(one)) != 0) {
        kos_log_line("kos_posix_test: setsockopt NB failed");
        close(fd);
        return;
    }
    if (getsockopt(fd, SOL_SOCKET, SO_NONBLOCK, &fl, &olen) != 0 || fl == 0) {
        kos_log_line("kos_posix_test: getsockopt NB failed");
        close(fd);
        return;
    }
    close(fd);
    kos_log_line("kos_posix_test: nonblock ok");
}

int main(void)
{
    test_entropy();
    test_passwd();
    test_sock_nonblock();
    kos_log_line("kos_posix_test: done");
    return 0;
}