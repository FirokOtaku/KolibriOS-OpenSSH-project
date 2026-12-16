#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

pid_t
waitpid(pid_t pid, int *status, int options)
{
	(void)pid;
	(void)options;
	if (status)
		*status = 0;
	errno = ECHILD;
	return -1;
}