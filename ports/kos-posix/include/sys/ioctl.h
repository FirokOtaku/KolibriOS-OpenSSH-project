#ifndef KOS_POSIX_SYS_IOCTL_H
#define KOS_POSIX_SYS_IOCTL_H

#include <sys/types.h>

struct winsize {
	unsigned short ws_row;
	unsigned short ws_col;
	unsigned short ws_xpixel;
	unsigned short ws_ypixel;
};

/* Placeholders; KolibriOS has no Unix ioctl namespace on sockets/tty yet. */
#ifndef TIOCGWINSZ
#define TIOCGWINSZ 0x5413
#endif
#ifndef TIOCSWINSZ
#define TIOCSWINSZ 0x5414
#endif
#ifndef TIOCGPGRP
#define TIOCGPGRP 0x540F
#endif
#ifndef TIOCSPGRP
#define TIOCSPGRP 0x5410
#endif

int ioctl(int fd, unsigned long request, ...);

#endif /* KOS_POSIX_SYS_IOCTL_H */