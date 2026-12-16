#include <netdb.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

int getaddrinfo(const char *node, const char *service,
    const struct addrinfo *hints, struct addrinfo **res)
{
	struct addrinfo *ai;
	struct sockaddr_in *sin;
	unsigned port = 0;
	int family = AF_INET;
	int socktype = SOCK_STREAM;

	if (res == NULL)
		return EAI_FAIL;
	*res = NULL;
	if (hints) {
		if (hints->ai_family != AF_UNSPEC && hints->ai_family != AF_INET)
			return EAI_FAMILY;
		if (hints->ai_family == AF_INET)
			family = AF_INET;
		if (hints->ai_socktype)
			socktype = hints->ai_socktype;
	}
	if (service && service[0])
		port = (unsigned)atoi(service);
	if (port == 0)
		port = 22;

	ai = calloc(1, sizeof(*ai));
	sin = calloc(1, sizeof(*sin));
	if (!ai || !sin) {
		free(ai);
		free(sin);
		return EAI_MEMORY;
	}
	sin->sin_family = AF_INET;
	sin->sin_port = htons((uint16_t)port);
	if (node == NULL || node[0] == '\0')
		sin->sin_addr = htonl(INADDR_ANY);
	else {
		struct in_addr a;
		if (inet_pton(AF_INET, node, &a) != 1) {
			free(ai);
			free(sin);
			return EAI_NONAME;
		}
		sin->sin_addr = a.s_addr;
	}
	ai->ai_family = family;
	ai->ai_socktype = socktype;
	ai->ai_protocol = IPPROTO_TCP;
	ai->ai_addrlen = sizeof(*sin);
	ai->ai_addr = (struct sockaddr *)sin;
	*res = ai;
	return 0;
}

void freeaddrinfo(struct addrinfo *res)
{
	while (res) {
		struct addrinfo *n = res->ai_next;
		free(res->ai_addr);
		free(res->ai_canonname);
		free(res);
		res = n;
	}
}

int getnameinfo(const struct sockaddr *sa, socklen_t salen,
    char *host, socklen_t hostlen, char *serv, socklen_t servlen, int flags)
{
	const struct sockaddr_in *sin;
	(void)flags;
	if (!sa || salen < sizeof(struct sockaddr_in))
		return EAI_FAIL;
	sin = (const struct sockaddr_in *)sa;
	if (host && hostlen)
	{
		struct in_addr a;
		a.s_addr = sin->sin_addr;
		inet_ntop(AF_INET, &a, host, hostlen);
	}
	if (serv && servlen) {
		unsigned p = ntohs(sin->sin_port);
		char tmp[16];
		unsigned i = 0, n = p;
		if (n == 0)
			tmp[i++] = '0';
		else {
			char rev[16];
			unsigned r = 0;
			while (n) {
				rev[r++] = (char)('0' + (n % 10));
				n /= 10;
			}
			while (r)
				tmp[i++] = rev[--r];
		}
		tmp[i] = '\0';
		strncpy(serv, tmp, servlen - 1);
		serv[servlen - 1] = '\0';
	}
	return 0;
}

struct hostent *gethostbyname(const char *name)
{
	static struct hostent he;
	static char *aliases[1];
	static char *addr_list[2];
	static struct in_addr addr;
	static char buf[64];

	if (!name)
		return NULL;
	if (inet_pton(AF_INET, name, &addr) != 1)
		return NULL;
	addr_list[0] = (char *)&addr;
	addr_list[1] = NULL;
	aliases[0] = NULL;
	he.h_name = (char *)name;
	he.h_aliases = aliases;
	he.h_addrtype = AF_INET;
	he.h_length = sizeof(addr);
	he.h_addr_list = addr_list;
	strncpy(buf, name, sizeof(buf) - 1);
	he.h_name = buf;
	return &he;
}

const char *
gai_strerror(int err)
{
	switch (err) {
	case EAI_AGAIN:
		return "temporary failure in name resolution";
	case EAI_FAIL:
		return "non-recoverable failure in name resolution";
	case EAI_FAMILY:
		return "address family not supported";
	case EAI_MEMORY:
		return "memory allocation failure";
	case EAI_NONAME:
		return "Name or service not known";
	default:
		return "unknown error";
	}
}