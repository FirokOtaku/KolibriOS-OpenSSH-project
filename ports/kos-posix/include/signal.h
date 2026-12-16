#ifndef KOS_SIGNAL_H
#define KOS_SIGNAL_H

#include <sys/types.h>
#include <string.h>

typedef int sig_atomic_t;
typedef unsigned long sigset_t;

#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_ERR ((void (*)(int))-1)

#define SIGHUP 1
#define SIGINT 2
#define SIGQUIT 3
#define SIGILL 4
#define SIGSEGV 11
#define SIGABRT 6
#define SIGFPE 8
#define SIGKILL 9
#define SIGPIPE 13
#define SIGALRM 14
#define SIGTERM 15
#define SIGCHLD 17
#define SIGCONT 18
#define SIGSTOP 19
#define SIGTSTP 20
#define SIGUSR1 10
#define SIGUSR2 12
#define SIGWINCH 28
#define SIGTTIN 21
#define SIGTTOU 22
#define SIGSYS 31
#define SIGBUS 7
#define SIGTRAP 5
#define NSIG 32

int kill(pid_t pid, int sig);

struct sigaction {
	void (*sa_handler)(int);
	void (*sa_sigaction)(int, void *, void *);
	unsigned sa_flags;
	void (*sa_restorer)(void);
	sigset_t sa_mask;
};

#define SA_RESTART 0x10000000
#define SA_NOCLDSTOP 0x00000001

#define SIG_BLOCK 0
#define SIG_UNBLOCK 1
#define SIG_SETMASK 2

static inline int sigemptyset(sigset_t *set) {
	if (set) *set = 0;
	return 0;
}
static inline int sigaddset(sigset_t *set, int signo) {
	(void)signo;
	if (set) *set = 0;
	return 0;
}
static inline int sigfillset(sigset_t *set) {
	if (set) *set = (sigset_t)-1;
	return 0;
}
static inline int sigprocmask(int how, const sigset_t *set, sigset_t *oset) {
	(void)how;
	(void)set;
	if (oset) *oset = 0;
	return 0;
}
static inline int sigaction(int signo, const struct sigaction *act, struct sigaction *oact) {
	(void)signo;
	(void)act;
	if (oact) memset(oact, 0, sizeof(*oact));
	return 0;
}
static inline void (*signal(int signo, void (*handler)(int)))(int) {
	(void)signo;
	return handler;
}

#endif