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
#define TCSADRAIN 1
#define TCSAFLUSH 2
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

#define VEOF 0
#define VEOL 1
#define VERASE 3
#define VINTR 8
#define VKILL 9
#define VMIN 16
#define VQUIT 10
#define VSTART 12
#define VSTOP 13
#define VTIME 17
#define VSUSP 14

#define IXANY 0x800
#define IXOFF 0x400
#define NOFLSH 0x80
#define TOSTOP 0x100
#define OPOST 0x1
#define CS7 0x0200

#define B0 0
#define B50 50
#define B75 75
#define B110 110
#define B134 134
#define B150 150
#define B200 200
#define B300 300
#define B600 600
#define B1200 1200
#define B1800 1800
#define B2400 2400
#define B4800 4800
#define B9600 9600
#define B19200 19200
#define B38400 38400
#define B57600 57600
#define B115200 115200
#define B230400 230400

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

static inline speed_t cfgetospeed(const struct termios *t) {
	return t ? t->c_ospeed : B38400;
}

static inline speed_t cfgetispeed(const struct termios *t) {
	return t ? t->c_ispeed : B38400;
}

#endif