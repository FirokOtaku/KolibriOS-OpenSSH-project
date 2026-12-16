#ifndef KOS_POSIX_SOCK_H
#define KOS_POSIX_SOCK_H

#include <stdbool.h>

bool kos_sock_is_nonblock(int sockfd);
void kos_sock_set_nonblock_flag(int sockfd, bool on);
bool kos_sock_is_socket(int sockfd);

#endif /* KOS_POSIX_SOCK_H */
