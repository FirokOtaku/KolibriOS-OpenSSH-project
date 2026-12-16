#include <netdb.h>
#include <resolv.h>

int h_errno;
struct __res_state _res;

int
res_init(void)
{
	_res.options |= RES_INIT;
	return 0;
}

int
res_query(const char *name, int class, int type, unsigned char *answer, int anslen)
{
	(void)name;
	(void)class;
	(void)type;
	(void)answer;
	(void)anslen;
	h_errno = NO_DATA;
	return -1;
}