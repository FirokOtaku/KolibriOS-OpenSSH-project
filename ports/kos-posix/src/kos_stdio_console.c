/*
 * KolibriOS OpenSSH stdio helpers.
 *
 * Note: mirroring stderr via libc __io_tab was attempted but PE linking of that
 * data symbol pulled in unresolved _pei386_runtime_relocator. Keep a stable
 * exported symbol for the sanitise_stdfd hook; real console mirroring can be
 * revisited once DLL data imports are sorted. Meanwhile ssh -V also prints to
 * stdout (console) — see third_party/openssh-portable/ssh.c.
 *
 * kos_open_devnull: Kolibri has no /dev/null. Provide a real fd backed by a
 * small file so stdfd_devnull / stdin_null / -n keep working after auth.
 */
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

void kos_mirror_stderr_to_console(void)
{
	/* no-op for now */
}

int kos_open_devnull(void)
{
	static const char *const paths[] = {
		"/tmp0/1/devnull",
		"/hd1/1/devnull",
		"/tmp0/1/nd",
		NULL
	};
	int i, fd;

	for (i = 0; paths[i] != NULL; i++) {
		fd = open(paths[i], O_RDWR | O_CREAT | O_TRUNC, 0666);
		if (fd >= 0)
			return fd;
	}
	errno = ENOENT;
	return -1;
}
