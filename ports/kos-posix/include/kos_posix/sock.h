#ifndef KOS_POSIX_SOCK_H
#define KOS_POSIX_SOCK_H

#include <stdbool.h>

bool kos_sock_is_nonblock(int sockfd);
void kos_sock_set_nonblock_flag(int sockfd, bool on);

#endif /* KOS_POSIX_SOCK_H */