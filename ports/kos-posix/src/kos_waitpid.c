#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

#include <kos_posix/session.h>

pid_t
waitpid(pid_t pid, int *status, int options)
{
	pid_t r = kos_session_wait(pid, status, options);
	if (r > 0)
		return r;
	if ((options & WNOHANG) && r == 0)
		return 0;
	if (status)
		*status = 0;
	errno = ECHILD;
	return -1;
}
