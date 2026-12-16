#ifndef NETINET_IP_H
#define NETINET_IP_H

#include <stdint.h>

struct ip {
	uint8_t ip_vhl;
	uint8_t ip_tos;
	uint16_t ip_len;
	uint16_t ip_id;
	uint16_t ip_off;
	uint8_t ip_ttl;
	uint8_t ip_p;
	uint16_t ip_sum;
	uint32_t ip_src;
	uint32_t ip_dst;
};

#endif