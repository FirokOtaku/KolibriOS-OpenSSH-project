#ifndef KOS_POSIX_SYS_TIME_H
#define KOS_POSIX_SYS_TIME_H

struct timeval {
	long tv_sec;
	long tv_usec;
};

#ifndef timerisset
#define timerisset(tvp) ((tvp)->tv_sec || (tvp)->tv_usec)
#endif

#ifndef timerclear
#define timerclear(tvp) ((tvp)->tv_sec = (tvp)->tv_usec = 0)
#endif

#ifndef timercmp
#define timercmp(a, b, CMP)					\
	(((a)->tv_sec == (b)->tv_sec) ?				\
	 ((a)->tv_usec CMP (b)->tv_usec) :			\
	 ((a)->tv_sec CMP (b)->tv_sec))
#endif


struct timezone {
	int tz_minuteswest;
	int tz_dsttime;
};

struct itimerval {
	struct timeval it_interval;
	struct timeval it_value;
};

#ifndef ITIMER_REAL
#define ITIMER_REAL    0
#define ITIMER_VIRTUAL 1
#define ITIMER_PROF    2
#endif

int getitimer(int which, struct itimerval *value);
int setitimer(int which, const struct itimerval *value, struct itimerval *ovalue);
int gettimeofday(struct timeval *tv, void *tz);

#endif /* KOS_POSIX_SYS_TIME_H */