#include <stdarg.h>
#include <stdio.h>
#include <syslog.h>

void
openlog(const char *ident, int option, int facility)
{
	(void)ident;
	(void)option;
	(void)facility;
}

void
syslog(int priority, const char *fmt, ...)
{
	va_list ap;
	(void)priority;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	va_end(ap);
}

void
closelog(void)
{
}