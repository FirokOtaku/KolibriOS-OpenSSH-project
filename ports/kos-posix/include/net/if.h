#ifndef KOS_POSIX_NET_IF_H
#define KOS_POSIX_NET_IF_H

#include <sys/types.h>
#include <sys/socket.h>

#define IF_NAMESIZE 16

struct ifreq {
	char ifr_name[IF_NAMESIZE];
	union {
		struct sockaddr ifru_addr;
		struct sockaddr ifru_dstaddr;
		struct sockaddr ifru_broadaddr;
		short ifru_flags;
		int ifru_metric;
		int ifru_mtu;
		char ifru_slave[IF_NAMESIZE];
		char ifru_newname[IF_NAMESIZE];
		char *ifru_data;
	} ifr_ifru;
};

#define ifr_addr ifr_ifru.ifru_addr
#define ifr_dstaddr ifr_ifru.ifru_dstaddr
#define ifr_broadaddr ifr_ifru.ifru_broadaddr
#define ifr_flags ifr_ifru.ifru_flags

struct if_nameindex {
	unsigned int if_index;
	char *if_name;
};

#endif