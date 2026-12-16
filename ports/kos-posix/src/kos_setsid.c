#include <unistd.h>

pid_t
setsid(void)
{
	return getpid();
}