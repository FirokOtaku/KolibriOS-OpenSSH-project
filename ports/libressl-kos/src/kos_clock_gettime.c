/* Kolibri stub: LibreSSL needs clock_gettime; newlib may lack it. */
#include <time.h>
#include <errno.h>

#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME 0
#endif

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	(void)clock_id;
	if (tp == 0) {
		errno = EFAULT;
		return -1;
	}
	/* Best-effort: seconds from time(), nsec unknown. */
	tp->tv_sec = time(0);
	tp->tv_nsec = 0;
	return 0;
}
