#pragma once

/* dksc: modified from upstream UAM/Mesa; see third_party/uam/README.dksc.md. */

/*
 * Minimal C11-style mutex facility used by the shader compiler.
 *
 * Upstream UAM ships a no-op implementation of this header.  A runtime shader
 * compiler with concurrent sessions needs real mutual exclusion for Mesa's
 * process-wide type and builtin-function caches, so this copy maps the small
 * subset of the C11 API used by the compiler onto pthreads or Windows SRW
 * locks.  This file is a dksc modification of the upstream Mesa header.
 */

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

typedef SRWLOCK mtx_t;

#define _MTX_INITIALIZER_NP SRWLOCK_INIT

enum
{
	mtx_plain = 0,
	mtx_recursive = 1,
	mtx_timed = 2,
};

static inline int mtx_init(mtx_t* mtx, int type)
{
	(void)type;
	InitializeSRWLock(mtx);
	return 0;
}

static inline void mtx_destroy(mtx_t* mtx)
{
	(void)mtx;
}

static inline int mtx_lock(mtx_t* mtx)
{
	AcquireSRWLockExclusive(mtx);
	return 0;
}

static inline int mtx_trylock(mtx_t* mtx)
{
	return TryAcquireSRWLockExclusive(mtx) ? 0 : 1;
}

static inline int mtx_unlock(mtx_t* mtx)
{
	ReleaseSRWLockExclusive(mtx);
	return 0;
}

#else

#include <pthread.h>

typedef pthread_mutex_t mtx_t;

#define _MTX_INITIALIZER_NP PTHREAD_MUTEX_INITIALIZER

enum
{
	mtx_plain = 0,
	mtx_recursive = 1,
	mtx_timed = 2,
};

static inline int mtx_init(mtx_t* mtx, int type)
{
	if (type == mtx_recursive)
	{
		pthread_mutexattr_t attr;
		if (pthread_mutexattr_init(&attr) != 0)
			return 1;
		pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
		int result = pthread_mutex_init(mtx, &attr);
		pthread_mutexattr_destroy(&attr);
		return result;
	}
	return pthread_mutex_init(mtx, NULL);
}

static inline void mtx_destroy(mtx_t* mtx)
{
	pthread_mutex_destroy(mtx);
}

static inline int mtx_lock(mtx_t* mtx)
{
	return pthread_mutex_lock(mtx);
}

static inline int mtx_trylock(mtx_t* mtx)
{
	return pthread_mutex_trylock(mtx);
}

static inline int mtx_unlock(mtx_t* mtx)
{
	return pthread_mutex_unlock(mtx);
}

#endif
