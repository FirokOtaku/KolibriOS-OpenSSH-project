/* no-op syslog for Kolibri LibreSSL builds */
#include <stdarg.h>
#include "syslog.h"

void openlog(const char *ident, int option, int facility)
{
	(void)ident; (void)option; (void)facility;
}
void syslog(int priority, const char *fmt, ...)
{
	(void)priority; (void)fmt;
}
void closelog(void) {}
