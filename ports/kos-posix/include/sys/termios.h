#ifndef KOS_SYS_TERMIOS_H
#define KOS_SYS_TERMIOS_H

#include <sys/types.h>

typedef unsigned int tcflag_t;
typedef unsigned char cc_t;
typedef unsigned int speed_t;

#define NCCS 32

struct termios {
	tcflag_t c_iflag;
	tcflag_t c_oflag;
	tcflag_t c_cflag;
	tcflag_t c_lflag;
	cc_t c_cc[NCCS];
	speed_t c_ispeed;
	speed_t c_ospeed;
};

#define TCSANOW 0
#define TCIFLUSH 1
#define TCOFLUSH 2
#define TCIOFLUSH 3

#define IGNBRK 0x001
#define IGNPAR 0x004
#define PARMRK 0x010
#define INPCK 0x020
#define ISTRIP 0x040
#define INLCR 0x080
#define IGNCR 0x100
#define ICRNL 0x200
#define IXON 0x800
#define CSIZE 0x0300
#define CS8 0x0300
#define PARENB 0x1000
#define PARODD 0x2000
#define CREAD 0x0800
#define CLOCAL 0x8000
#define ECHO 0x0008
#define ECHOE 0x0010
#define ECHOK 0x0020
#define ECHONL 0x0040
#define ISIG 0x0001
#define ICANON 0x0002

#define VMIN 16
#define VTIME 17
#define VEOL 11

#define B0 0
#define B38400 38400
#define B115200 115200

static inline int tcgetattr(int fd, struct termios *t) {
	(void)fd;
	if (t) {
		t->c_iflag = 0;
		t->c_oflag = 0;
		t->c_cflag = CS8 | CREAD | CLOCAL;
		t->c_lflag = 0;
		t->c_ispeed = B38400;
		t->c_ospeed = B38400;
	}
	return 0;
}

static inline int tcsetattr(int fd, int opt, const struct termios *t) {
	(void)fd;
	(void)opt;
	(void)t;
	return 0;
}

static inline int cfsetospeed(struct termios *t, speed_t s) {
	if (t) t->c_ospeed = s;
	return 0;
}

static inline int cfsetispeed(struct termios *t, speed_t s) {
	if (t) t->c_ispeed = s;
	return 0;
}

#endif