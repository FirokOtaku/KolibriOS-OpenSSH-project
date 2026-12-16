/*
 * Process model stubs for KolibriOS (no Unix fork).
 */
#include <unistd.h>
#include <sys/errno.h>
#include <sys/ksys.h>

pid_t getpid(void)
{
    unsigned slot;

    asm volatile("int $0x40" : "=a"(slot) : "a"(18), "b"(7) : "memory");
    return (pid_t)slot;
}

pid_t getpgrp(void)
{
    return getpid();
}

pid_t getppid(void)
{
    return 1;
}

/*
 * P1-3 client: fork is not required.
 * P2-1 sshd: replace privsep child with Kolibri thread / new task (TODO).
 */
pid_t fork(void)
{
    errno = ENOSYS;
    return (pid_t)-1;
}

unsigned int sleep(unsigned int seconds)
{
    _ksys_wait_event_timeout(seconds * 1000u);
    return 0;
}

/* Reserved for sshd accept-loop worker spawn (P2-1). */
int kos_process_spawn_worker(void *(*fn)(void *), void *arg)
{
    (void)fn;
    (void)arg;
    errno = ENOSYS;
    return -1;
}