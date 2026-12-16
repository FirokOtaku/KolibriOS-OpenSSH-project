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

#endif /* KOS_POSIX_SYS_TIME_H */