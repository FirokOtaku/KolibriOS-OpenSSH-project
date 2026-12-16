#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>

int inet_pton(int af, const char *src, void *dst)
{
	struct in_addr *a = (struct in_addr *)dst;
	unsigned b0, b1, b2, b3;
	if (af != AF_INET || !src || !dst)
		return -1;
	if (sscanf(src, "%u.%u.%u.%u", &b0, &b1, &b2, &b3) != 4)
		return 0;
	if (b0 > 255 || b1 > 255 || b2 > 255 || b3 > 255)
		return 0;
	a->s_addr = htonl((b0 << 24) | (b1 << 16) | (b2 << 8) | b3);
	return 1;
}

const char *inet_ntop(int af, const void *src, char *dst, socklen_t size)
{
	const struct in_addr *a;
	unsigned u;
	if (af != AF_INET || !src || !dst || size < 16)
		return NULL;
	a = (const struct in_addr *)src;
	u = ntohl(a->s_addr);
	snprintf(dst, size, "%u.%u.%u.%u",
	    (u >> 24) & 0xff, (u >> 16) & 0xff, (u >> 8) & 0xff, u & 0xff);
	return dst;
}