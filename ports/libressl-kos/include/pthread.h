/* Kolibri single-threaded pthread stubs for LibreSSL. */
#ifndef KOS_LIBRESSL_PTHREAD_H
#define KOS_LIBRESSL_PTHREAD_H

#ifdef __cplusplus
extern "C" {
#endif

typedef int pthread_once_t;
typedef int pthread_mutex_t;
typedef int pthread_t;
typedef void pthread_mutexattr_t;

#define PTHREAD_ONCE_INIT 0
#define PTHREAD_MUTEX_INITIALIZER 0

static inline int pthread_once(pthread_once_t *once, void (*cb)(void))
{
	if (once == 0 || cb == 0)
		return 22; /* EINVAL */
	if (*once == 0) {
		*once = 1;
		cb();
	}
	return 0;
}

static inline pthread_t pthread_self(void) { return 1; }
static inline int pthread_equal(pthread_t a, pthread_t b) { return a == b; }

static inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
	(void)a;
	if (m) *m = 0;
	return 0;
}
static inline int pthread_mutex_lock(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_unlock(pthread_mutex_t *m) { (void)m; return 0; }
static inline int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }

#ifdef __cplusplus
}
#endif
#endif
