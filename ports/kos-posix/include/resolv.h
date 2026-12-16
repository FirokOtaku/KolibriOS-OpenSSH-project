/*
 * KolibriOS kos-posix — minimal resolver declarations for OpenSSH headers.
 * No real DNS resolver; see stubs/kos_getrrsetbyname.c.
 */
#ifndef _RESOLV_H_
#define _RESOLV_H_

#include <sys/types.h>

struct __res_state {
	unsigned int options;
};

#define RES_INIT 0x00000001

int res_init(void);
int res_query(const char *name, int class, int type, unsigned char *answer, int anslen);

#endif /* _RESOLV_H_ */