#include <errno.h>
#include <signal.h>
#include <sys/types.h>

int
kill(pid_t pid, int sig)
{
	(void)pid;
	(void)sig;
	errno = ENOSYS;
	return -1;
}