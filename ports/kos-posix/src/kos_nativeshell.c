/*
 * KolibriOS Shell 0.8.4-compatible command engine over SSH pipes (P2-2).
 *
 * Stock /sys/shell drives I/O through console.obj and cannot export
 * stdin/stdout to SSH. This hosts the same command set and '#' prompt
 * inside the session worker. Builtin "shell" launches GUI /sys/shell.
 * Process listing uses syscall 9 (_ksys_thread_info), same as Shell cmd_ps.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include <sys/ksys.h>

#include <kos_posix/nativeshell.h>
#include <kos_posix/paths.h>
#include <kos_posix/pipe.h>

#define KOS_NS_LINE 512
#define KOS_NS_CWD  256

struct kos_ns {
	int in_fd;
	int out_fd;
	int err_fd;
	char cwd[KOS_NS_CWD];
	const char *shell_bin;
	int want_exit;
};

static void
ns_printf(struct kos_ns *ns, const char *fmt, ...)
{
	char buf[1024];
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (n <= 0)
		return;
	if ((size_t)n >= sizeof(buf))
		n = (int)sizeof(buf) - 1;
	(void)kos_pipe_write_wait(ns->out_fd, buf, (size_t)n);
}

static void
ns_eprintf(struct kos_ns *ns, const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	int n;
	int fd = ns->err_fd >= 0 ? ns->err_fd : ns->out_fd;

	va_start(ap, fmt);
	n = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (n <= 0)
		return;
	if ((size_t)n >= sizeof(buf))
		n = (int)sizeof(buf) - 1;
	(void)kos_pipe_write_wait(fd, buf, (size_t)n);
}

static int
ns_read_line(struct kos_ns *ns, char *buf, size_t cap)
{
	size_t n = 0;

	while (n + 1 < cap) {
		char c;
		ssize_t r = kos_pipe_read_wait(ns->in_fd, &c, 1);
		if (r <= 0)
			return n > 0 ? (int)n : -1;
		if (c == '\r')
			continue;
		if (c == '\n')
			break;
		if (c == 0x04 && n == 0)
			return -1;
		if (c == 0x7f || c == 0x08) {
			if (n > 0)
				n--;
			continue;
		}
		buf[n++] = c;
	}
	buf[n] = '\0';
	return (int)n;
}

static void
ns_trim(char *line)
{
	char *p = line;
	char *e;

	while (*p && isspace((unsigned char)*p))
		p++;
	if (p != line)
		memmove(line, p, strlen(p) + 1);
	e = line + strlen(line);
	while (e > line && isspace((unsigned char)e[-1]))
		*--e = '\0';
}

static void
ns_split(char *line, char **cmd, char **arg)
{
	char *p;

	*cmd = line;
	p = strchr(line, ' ');
	if (p) {
		*p++ = '\0';
		while (*p && isspace((unsigned char)*p))
			p++;
		*arg = p;
	} else {
		*arg = "";
	}
}

static void
cmd_help(struct kos_ns *ns)
{
	static const char *names[] = {
	    "about", "cd", "clear", "date", "echo", "exit", "free", "help",
	    "kill", "ls", "ps", "pwd", "reboot", "rm", "run", "shell",
	    "sleep", "touch", "uptime", "ver", NULL
	};
	int i, n;

	for (n = 0; names[n]; n++)
		;
	ns_printf(ns, "  %d commands available:\r\n", n);
	for (i = 0; names[i]; i++) {
		ns_printf(ns, "    %-12s", names[i]);
		if ((i + 1) % 3 == 0)
			ns_printf(ns, "\r\n");
	}
	if (n % 3 != 0)
		ns_printf(ns, "\r\n");
	ns_printf(ns,
	    "  (Shell 0.8.4 set over SSH; GUI binary: %s)\r\n",
	    ns->shell_bin);
}

static void
cmd_about(struct kos_ns *ns)
{
	ns_printf(ns, "Shell 0.8.4\r\n");
	ns_printf(ns, "  OpenSSH session host of KolibriOS Shell commands\r\n");
	ns_printf(ns, "  Image shell binary: %s\r\n", ns->shell_bin);
}

static void
cmd_pwd(struct kos_ns *ns)
{
	ns_printf(ns, "%s\r\n", ns->cwd);
}

static void
cmd_cd(struct kos_ns *ns, const char *arg)
{
	ksys_file_info_t info;
	const char *np = (arg && arg[0]) ? arg : "/sys";

	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(np, &info) != 0) {
		ns_eprintf(ns, "  cd: no such path\r\n");
		return;
	}
	strncpy(ns->cwd, np, sizeof(ns->cwd) - 1);
	ns->cwd[sizeof(ns->cwd) - 1] = '\0';
}

static void
cmd_echo(struct kos_ns *ns, const char *arg)
{
	ns_printf(ns, "%s\r\n", arg ? arg : "");
}

static void
cmd_clear(struct kos_ns *ns)
{
	ns_printf(ns, "\033[2J\033[H");
}

static void
cmd_ls(struct kos_ns *ns, const char *arg)
{
	ksys_file_info_t info;
	const char *p = (arg && arg[0]) ? arg : ns->cwd;

	memset(&info, 0, sizeof(info));
	if (_ksys_file_info(p, &info) != 0) {
		ns_eprintf(ns, "  File '%s' not found.\r\n", p);
		return;
	}
	ns_printf(ns, "%s  size=%llu\r\n", p, (unsigned long long)info.size);
}

static void
cmd_ps(struct kos_ns *ns, const char *arg)
{
	ksys_thread_t ti;
	int i, n, sel;
	char name[13];

	sel = (arg && arg[0]) ? 1 : 0;
	ns_printf(ns, "      PID        NAME RAM KB\r\n");

	for (i = 1;; i++) {
		int k;

		memset(&ti, 0, sizeof(ti));
		n = _ksys_thread_info(&ti, i);
		if (n < 0)
			break;
		if (ti.slot_state == 9) {
			if (i >= n)
				break;
			continue;
		}
		memcpy(name, ti.name, 12);
		name[12] = '\0';
		for (k = 11; k >= 0 && (name[k] == ' ' || name[k] == '\0'); k--)
			name[k] = '\0';
		if (!sel || strncasecmp(arg, name, strlen(arg)) == 0) {
			ns_printf(ns, "  %7d %11s %u\r\n",
			    ti.pid, name, (unsigned)((ti.memused + 1) / 1024));
		}
		if (i >= n)
			break;
	}
}

static void
cmd_run_exec(struct kos_ns *ns, const char *path, const char *args)
{
	int st;

	if (!path || !path[0]) {
		ns_eprintf(ns, "  run: need path\r\n");
		return;
	}
	st = _ksys_exec(path, (char *)(args ? args : ""), 0);
	if (st < 0)
		ns_eprintf(ns, "  exec failed: %s (status %d)\r\n", path, st);
	else
		ns_printf(ns, "  '%s' started. PID = %d\r\n", path, st);
}

static int
ns_dispatch(struct kos_ns *ns, char *line)
{
	char *cmd, *arg;

	ns_trim(line);
	if (!line[0])
		return 0;
	ns_split(line, &cmd, &arg);

	if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "logout") == 0) {
		ns->want_exit = 1;
		return 0;
	}
	if (strcmp(cmd, "help") == 0) { cmd_help(ns); return 0; }
	if (strcmp(cmd, "about") == 0) { cmd_about(ns); return 0; }
	if (strcmp(cmd, "pwd") == 0) { cmd_pwd(ns); return 0; }
	if (strcmp(cmd, "cd") == 0) { cmd_cd(ns, arg); return 0; }
	if (strcmp(cmd, "echo") == 0) { cmd_echo(ns, arg); return 0; }
	if (strcmp(cmd, "clear") == 0) { cmd_clear(ns); return 0; }
	if (strcmp(cmd, "ls") == 0) { cmd_ls(ns, arg); return 0; }
	if (strcmp(cmd, "ps") == 0) { cmd_ps(ns, arg); return 0; }
	if (strcmp(cmd, "free") == 0) {
		ns_printf(ns, "  free: see ps for per-process RAM\r\n");
		return 0;
	}
	if (strcmp(cmd, "date") == 0) {
		ns_printf(ns, "  date: not exported yet\r\n");
		return 0;
	}
	if (strcmp(cmd, "ver") == 0) {
		ns_printf(ns, "Shell 0.8.4\r\n");
		return 0;
	}
	if (strcmp(cmd, "sleep") == 0) {
		int t = arg && arg[0] ? atoi(arg) : 0;
		if (t < 0) t = 0;
		_ksys_delay((unsigned)t);
		return 0;
	}
	if (strcmp(cmd, "uptime") == 0) {
		ns_printf(ns, "  uptime: not exported yet\r\n");
		return 0;
	}
	if (strcmp(cmd, "shell") == 0) {
		cmd_run_exec(ns, ns->shell_bin, arg);
		return 0;
	}
	if (strcmp(cmd, "run") == 0) {
		char *path = arg;
		char *pargs = strchr(arg, ' ');
		if (pargs) {
			*pargs++ = '\0';
			while (*pargs && isspace((unsigned char)*pargs))
				pargs++;
		} else
			pargs = "";
		cmd_run_exec(ns, path, pargs);
		return 0;
	}
	if (strcmp(cmd, "touch") == 0) {
		if (!arg || !arg[0]) {
			ns_eprintf(ns, "  touch <file name>\r\n");
		} else {
			ksys_file_status_t st = _ksys_file_write(arg, 0, 0, "");
			if (st.status != 0)
				ns_eprintf(ns, "  touch failed: %s\r\n", arg);
		}
		return 0;
	}
	if (strcmp(cmd, "rm") == 0 || strcmp(cmd, "kill") == 0 ||
	    strcmp(cmd, "reboot") == 0 || strcmp(cmd, "shutdown") == 0) {
		ns_eprintf(ns, "  %s: not enabled over SSH yet\r\n", cmd);
		return 0;
	}
	if (cmd[0] == '/' || strchr(cmd, '/')) {
		cmd_run_exec(ns, cmd, arg);
		return 0;
	}
	ns_eprintf(ns, "  Error!\r\n");
	return 0;
}

void
kos_nativeshell_interactive(int cin_r, int cout_w, int cerr_w,
    const char *shell_bin)
{
	struct kos_ns ns;
	char line[KOS_NS_LINE];

	memset(&ns, 0, sizeof(ns));
	ns.in_fd = cin_r;
	ns.out_fd = cout_w;
	ns.err_fd = cerr_w;
	ns.shell_bin = shell_bin ? shell_bin : KOS_PATH_DEFAULT_SHELL;
	strncpy(ns.cwd, "/sys", sizeof(ns.cwd) - 1);

	ns_printf(&ns, "Shell 0.8.4\r\n");
	ns_printf(&ns,
	    "KolibriOS Shell commands over SSH "
	    "( /sys/shell console.obj cannot export stdio ).\r\n");
	ns_printf(&ns, "GUI binary: %s — type 'shell' to launch it.\r\n",
	    ns.shell_bin);
	ns_printf(&ns, "Type help. exit/logout ends the session.\r\n");

	while (!ns.want_exit) {
		ns_printf(&ns, "# ");
		if (ns_read_line(&ns, line, sizeof(line)) < 0)
			break;
		ns_dispatch(&ns, line);
	}
	ns_printf(&ns, "logout\r\n");
}
