/* Minimal sys/ioctl.h for LibreSSL on Kolibri/newlib. */
#ifndef KOS_LIBRESSL_SYS_IOCTL_H
#define KOS_LIBRESSL_SYS_IOCTL_H
int ioctl(int fd, unsigned long request, ...);
#endif
