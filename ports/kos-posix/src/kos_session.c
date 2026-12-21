/*
 * Fork-less SSH session worker for KolibriOS (P2-2).
 *
 * Interactive path hosts Shell 0.8.4 command set over pipes
 * (kos_nativeshell). Stock /sys/shell uses console.obj and cannot export
 * stdio; builtin path still launches that GUI binary via _ksys_exec.
 */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pwd.h>

#include <sys/ksys.h>
#include <sys/wait.h>

#include <kos_posix/paths.h>
#include <kos_posix/pipe.h>
#include <kos_posix/session.h>
#include <kos_posix/nativeshell.h>
#include <kos_posix/shellbridge.h>

#define KOS_SESSION_MAX 8

static kos_sftp_runner_fn kos_sftp_runner;
static struct passwd *kos_sftp_pw;

void
kos_session_register_sftp(kos_sftp_runner_fn fn)
{
	kos_sftp_runner = fn;
}

void
kos_session_set_sftp_pw(struct passwd *pw)
{
	kos_sftp_pw = pw;
}

#define KOS_WORKER_STACK 65536

struct kos_child {
	int used;
	int exited;
	int status;
	pid_t pid;
};

struct kos_worker_arg {
	pid_t pid;
	int cin_r;
	int cout_w;
	int cerr_w;
	char *command; /* NULL = interactive; heap copy */
	char *shell_path;
};

static struct kos_child children[KOS_SESSION_MAX];
static pid_t next_vpid = 1000;
static struct kos_worker_arg *volatile pending_arg;

static void
out_write(int fd, const char *s)
{
	if (!s || fd < 0)
		return;
	(void)kos_pipe_write_wait(fd, s, strlen(s));
}

pid_t
kos_session_alloc_pid(void)
{
	int i;
	pid_t pid = next_vpid++;

	if (next_vpid < 1000)
		next_vpid = 1000;
	for (i = 0; i < KOS_SESSION_MAX; i++) {
		if (!children[i].used) {
			children[i].used = 1;
			children[i].exited = 0;
			children[i].status = 0;
			children[i].pid = pid;
			return pid;
		}
	}
	errno = EAGAIN;
	return (pid_t)-1;
}

void
kos_session_child_exit(pid_t pid, int status)
{
	int i;
	for (i = 0; i < KOS_SESSION_MAX; i++) {
		if (children[i].used && children[i].pid == pid) {
			children[i].status = status;
			children[i].exited = 1;
			return;
		}
	}
}

pid_t
kos_session_wait(pid_t pid, int *status, int options)
{
	int i;
	for (i = 0; i < KOS_SESSION_MAX; i++) {
		if (!children[i].used || !children[i].exited)
			continue;
		if (pid != (pid_t)-1 && children[i].pid != pid)
			continue;
		if (status)
			*status = children[i].status;
		{
			pid_t got = children[i].pid;
			children[i].used = 0;
			children[i].exited = 0;
			return got;
		}
	}
	if (options & WNOHANG) {
		errno = 0;
		return 0;
	}
	errno = ECHILD;
	return (pid_t)-1;
}

static int
cmd_is_true(const char *command)
{
	const char *p;
	if (!command)
		return 0;
	p = command;
	while (*p && isspace((unsigned char)*p))
		p++;
	if (strcmp(p, "true") == 0 || strcmp(p, ":") == 0)
		return 1;
	if (strcmp(p, "/bin/true") == 0 || strcmp(p, "/usr/bin/true") == 0)
		return 1;
	return 0;
}

static void
run_exec(int out, int err, const char *path, char *args)
{
	int st;
	char msg[256];

	if (!path || !path[0]) {
		out_write(err, "empty path\r\n");
		return;
	}
	st = _ksys_exec(path, args ? args : "", 0);
	if (st < 0) {
		snprintf(msg, sizeof(msg), "exec failed: %s (status %d)\r\n", path, st);
		out_write(err, msg);
	} else {
		snprintf(msg, sizeof(msg),
		    "[launched %s as Kolibri task; output is not captured over SSH]\r\n",
		    path);
		out_write(out, msg);
	}
}

static void
interactive_loop(struct kos_worker_arg *a)
{
	const char *shell = a->shell_path ? a->shell_path : KOS_PATH_DEFAULT_SHELL;

	/* Drive the real /sys/shell through the console.obj shim bridge. */
	(void)shell;
	kos_shellbridge_interactive(a->cin_r, a->cout_w, a->cerr_w, shell);
}

static int
cmd_is_internal_sftp(const char *command)
{
	const char *p;
	if (!command)
		return 0;
	p = command;
	while (*p && isspace((unsigned char)*p))
		p++;
	if (strncmp(p, "internal-sftp", 13) != 0)
		return 0;
	return (p[13] == '\0' || p[13] == ' ' || p[13] == '\t');
}

static void
run_command(struct kos_worker_arg *a)
{
	char buf[512];
	char *path, *args;
	int code;

	if (cmd_is_true(a->command))
		return;

	if (cmd_is_internal_sftp(a->command)) {
		if (!kos_sftp_runner) {
			out_write(a->cerr_w, "internal-sftp not registered\r\n");
			return;
		}
		code = kos_sftp_runner(a->cin_r, a->cout_w, a->cerr_w,
		    a->command, kos_sftp_pw);
		(void)code;
		return;
	}

	strncpy(buf, a->command, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = '\0';
	path = buf;
	while (*path && isspace((unsigned char)*path))
		path++;
	args = strchr(path, ' ');
	if (args) {
		*args++ = '\0';
		while (*args && isspace((unsigned char)*args))
			args++;
	} else {
		args = "";
	}
	run_exec(a->cout_w, a->cerr_w, path, args);
}

static void
worker_body(struct kos_worker_arg *a)
{
	int code = 0;

	if (a->command == NULL)
		interactive_loop(a);
	else
		run_command(a);

	if (a->cin_r >= 0)
		(void)kos_pipe_close(a->cin_r);
	if (a->cout_w >= 0)
		(void)kos_pipe_close(a->cout_w);
	if (a->cerr_w >= 0)
		(void)kos_pipe_close(a->cerr_w);

	kos_session_child_exit(a->pid, code << 8);
	free(a->command);
	free(a->shell_path);
	free(a);
}

/* Kolibri thread entry takes no arguments. */
static void
worker_entry(void)
{
	struct kos_worker_arg *a = pending_arg;
	pending_arg = NULL;
	if (a)
		worker_body(a);
}

pid_t
kos_session_start(int cin_r, int cout_w, int cerr_w,
    const char *command, const char *shell_path)
{
	struct kos_worker_arg *a;
	void *stack;
	int tid;
	pid_t pid;

	pid = kos_session_alloc_pid();
	if (pid < 0)
		return (pid_t)-1;

	if (command && cmd_is_true(command)) {
		if (cin_r >= 0)
			(void)kos_pipe_close(cin_r);
		if (cout_w >= 0)
			(void)kos_pipe_close(cout_w);
		if (cerr_w >= 0)
			(void)kos_pipe_close(cerr_w);
		kos_session_child_exit(pid, 0);
		return pid;
	}

	a = calloc(1, sizeof(*a));
	if (!a) {
		errno = ENOMEM;
		return (pid_t)-1;
	}
	a->pid = pid;
	a->cin_r = cin_r;
	a->cout_w = cout_w;
	a->cerr_w = cerr_w;
	a->command = command ? strdup(command) : NULL;
	a->shell_path = strdup(shell_path ? shell_path : KOS_PATH_DEFAULT_SHELL);

	stack = malloc(KOS_WORKER_STACK);
	if (!stack) {
		worker_body(a); /* sync fallback */
		return pid;
	}

	pending_arg = a;
	tid = _ksys_create_thread((void *)worker_entry,
	    (char *)stack + KOS_WORKER_STACK);
	if (tid == -1) {
		pending_arg = NULL;
		fprintf(stderr, "Kolibri: create_thread failed; sync worker pid=%ld\n",
		    (long)pid);
		worker_body(a);
		free(stack);
		return pid;
	}
	fprintf(stderr, "Kolibri: create_thread tid=%d worker pid=%ld\n",
	    tid, (long)pid);
	/* Wait until worker picks up arg (or give up quickly). */
	{
		int spins = 0;
		while (pending_arg != NULL && spins++ < 1000)
			_ksys_thread_yield();
	}
	return pid;
}
