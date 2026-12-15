/*
 * Minimal TCP echo server for KolibriOS P0-2.
 * Listens on 0.0.0.0:2222, single-client loop, echoes bytes back.
 */
#include <stdint.h>
#include <string.h>

#include <arpa/inet.h>
#include <kos_posix/log.h>
#include <sys/socket.h>

#include <sys/ksys.h>

#define ECHO_PORT   2222
#define RECV_CHUNK  1500

#define KOS_EVM_STACK 128u
#define KOS_EVENT_NETWORK 8u

enum { KOS_SOCK_OK = 0, KOS_SOCK_FAIL = -1 };

static void arm_net_events(void)
{
    _ksys_set_event_mask(KOS_EVM_STACK);
}

static int poll_net_event_ms(unsigned timeout_ms)
{
    uint32_t ev = _ksys_wait_event_timeout(timeout_ms);
    return ev == KOS_EVENT_NETWORK;
}

static int serve_client(int fd)
{
    char buf[RECV_CHUNK];
    ssize_t n;

    kos_log_line("tcp_echo: client connected");
    for (;;) {
        n = recv(fd, buf, sizeof(buf), 0);
        if (n < 0)
            continue;
        if (n == 0)
            break;
        if (send(fd, buf, (size_t)n, 0) < 0)
            break;
    }
    close(fd);
    kos_log_line("tcp_echo: client closed");
    return KOS_SOCK_OK;
}

int main(void)
{
    struct sockaddr_in addr;
    int listen_fd;
    int client_fd;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(ECHO_PORT);
    addr.sin_addr = INADDR_ANY; /* Kolibri: sin_addr is uint32_t, not in_addr */

    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        kos_log_line("tcp_echo: socket() failed");
        return 1;
    }

    if (bind(listen_fd, (struct sockaddr *)&addr, KOS_SOCKADDR_IN_LEN) < 0) {
        kos_log_line("tcp_echo: bind() failed");
        close(listen_fd);
        return 1;
    }

    if (listen(listen_fd, 1) < 0) {
        kos_log_line("tcp_echo: listen() failed");
        close(listen_fd);
        return 1;
    }

    kos_log_line("tcp_echo: listening on 0.0.0.0:2222");
    arm_net_events();

    for (;;) {
        struct sockaddr_in peer;
        socklen_t peerlen = sizeof(peer);

        (void)poll_net_event_ms(1000);
        client_fd = accept(listen_fd, (struct sockaddr *)&peer, &peerlen);
        if (client_fd < 0)
            continue;
        serve_client(client_fd);
    }
}