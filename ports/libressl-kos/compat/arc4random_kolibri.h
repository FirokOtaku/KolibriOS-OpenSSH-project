/* KolibriOS arc4random hooks for LibreSSL compat. */
#ifndef ARC4RANDOM_KOLIBRI_H
#define ARC4RANDOM_KOLIBRI_H

#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>

static pthread_mutex_t arc4random_mtx = PTHREAD_MUTEX_INITIALIZER;
#define _ARC4_LOCK()   pthread_mutex_lock(&arc4random_mtx)
#define _ARC4_UNLOCK() pthread_mutex_unlock(&arc4random_mtx)
#define _ARC4_ATFORK(f) ((void)(f))

static inline void
_getentropy_fail(void)
{
	/* No SIGKILL semantics required for Kolibri smoke; abort softly. */
	_exit(1);
}

static inline void
_rs_forkdetect(void)
{
	/* Kolibri has no fork; nothing to do. */
}

static inline int
_rs_allocate(struct _rs **rsp, struct _rsx **rsxp)
{
	*rsp = calloc(1, sizeof(**rsp));
	if (*rsp == NULL)
		return -1;
	*rsxp = calloc(1, sizeof(**rsxp));
	if (*rsxp == NULL) {
		free(*rsp);
		*rsp = NULL;
		return -1;
	}
	return 0;
}

#endif /* ARC4RANDOM_KOLIBRI_H */
