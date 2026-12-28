/* Fils d'execution POSIX, ecrits au-dessus des appels fil_cree et futex du noyau */
#ifndef PTHREAD_H
#define PTHREAD_H
#include "libc.h"

typedef struct { int detache, herite, politique; struct sched_param param; size_t pile_taille, garde; void *pile; int initialise; } pthread_attr_t;
typedef struct { u32 mot; int type, pshared, protocole, plafond; int proprio; u32 compte;
    int robuste, incoherent; struct maillon_robuste maillon; } pthread_mutex_t;
typedef struct { int type, pshared, protocole, plafond, initialise, robuste; } pthread_mutexattr_t;
#define PTHREAD_MUTEX_STALLED 0
#define PTHREAD_MUTEX_ROBUST 1
typedef struct { u32 seq, attentes; int horloge, pshared; } pthread_cond_t;
typedef struct { int horloge, pshared, initialise; } pthread_condattr_t;
typedef struct { u32 mot, seq; int lecteurs, ecrivain, attente_e, pshared; } pthread_rwlock_t;
typedef struct { int pshared, initialise; } pthread_rwlockattr_t;
typedef struct { u32 mot, seq, total, arrives, tour; int pshared; } pthread_barrier_t;
typedef struct { int pshared; } pthread_barrierattr_t;
typedef struct { u32 mot; } pthread_spinlock_t;
typedef u32 pthread_once_t;

#define PTHREAD_MUTEX_INITIALIZER { 0, 0, 0, 0, 0, 0, 0 }
#define PTHREAD_COND_INITIALIZER { 0, 0, 0, 0 }
#define PTHREAD_RWLOCK_INITIALIZER { 0, 0, 0, 0, 0, 0 }
#define PTHREAD_ONCE_INIT 0
enum { PTHREAD_CREATE_JOINABLE, PTHREAD_CREATE_DETACHED };
enum { PTHREAD_MUTEX_NORMAL, PTHREAD_MUTEX_ERRORCHECK, PTHREAD_MUTEX_RECURSIVE };
#define PTHREAD_MUTEX_DEFAULT PTHREAD_MUTEX_NORMAL
/* des macros : un programme peut les tester avec #ifdef */
#define PTHREAD_PROCESS_PRIVATE 0
#define PTHREAD_PROCESS_SHARED 1
enum { PTHREAD_INHERIT_SCHED, PTHREAD_EXPLICIT_SCHED };
enum { PTHREAD_SCOPE_SYSTEM, PTHREAD_SCOPE_PROCESS };
enum { PTHREAD_PRIO_NONE, PTHREAD_PRIO_INHERIT, PTHREAD_PRIO_PROTECT };
enum { PTHREAD_CANCEL_ENABLE, PTHREAD_CANCEL_DISABLE };
enum { PTHREAD_CANCEL_DEFERRED, PTHREAD_CANCEL_ASYNCHRONOUS };
#define PTHREAD_CANCELED ((void *)-1)
#define PTHREAD_BARRIER_SERIAL_THREAD (-1)

int pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
void pthread_exit(void *) __attribute__((noreturn));
int pthread_join(pthread_t, void **), pthread_detach(pthread_t), pthread_equal(pthread_t, pthread_t);
pthread_t pthread_self(void);
int pthread_once(pthread_once_t *, void (*)(void));
int pthread_atfork(void (*)(void), void (*)(void), void (*)(void));
int pthread_cancel(pthread_t), pthread_setcancelstate(int, int *), pthread_setcanceltype(int, int *);
void pthread_testcancel(void);
struct __nettoyage { void (*f)(void *); void *arg; struct __nettoyage *suiv; };
void __pousse_nettoyage(struct __nettoyage *), __tire_nettoyage(struct __nettoyage *, int);
#define pthread_cleanup_push(fn, a) do { struct __nettoyage __n = { (fn), (a), 0 }; __pousse_nettoyage(&__n)
#define pthread_cleanup_pop(x) __tire_nettoyage(&__n, (x)); } while (0)

int pthread_key_create(pthread_key_t *, void (*)(void *)), pthread_key_delete(pthread_key_t);
int pthread_setspecific(pthread_key_t, const void *); void *pthread_getspecific(pthread_key_t);

int pthread_attr_init(pthread_attr_t *), pthread_attr_destroy(pthread_attr_t *);
int pthread_attr_setdetachstate(pthread_attr_t *, int), pthread_attr_getdetachstate(const pthread_attr_t *, int *);
int pthread_attr_setstacksize(pthread_attr_t *, size_t), pthread_attr_getstacksize(const pthread_attr_t *, size_t *);
int pthread_attr_setstack(pthread_attr_t *, void *, size_t), pthread_attr_getstack(const pthread_attr_t *, void **, size_t *);
int pthread_attr_setstackaddr(pthread_attr_t *, void *), pthread_attr_getstackaddr(const pthread_attr_t *, void **);
int pthread_attr_setguardsize(pthread_attr_t *, size_t), pthread_attr_getguardsize(const pthread_attr_t *, size_t *);
int pthread_attr_setinheritsched(pthread_attr_t *, int), pthread_attr_getinheritsched(const pthread_attr_t *, int *);
int pthread_attr_setschedpolicy(pthread_attr_t *, int), pthread_attr_getschedpolicy(const pthread_attr_t *, int *);
int pthread_attr_setschedparam(pthread_attr_t *, const struct sched_param *), pthread_attr_getschedparam(const pthread_attr_t *, struct sched_param *);
int pthread_attr_setscope(pthread_attr_t *, int), pthread_attr_getscope(const pthread_attr_t *, int *);
int pthread_setschedparam(pthread_t, int, const struct sched_param *), pthread_getschedparam(pthread_t, int *, struct sched_param *);
int pthread_setschedprio(pthread_t, int), pthread_getcpuclockid(pthread_t, clockid_t *);
int pthread_getconcurrency(void), pthread_setconcurrency(int);

int pthread_mutex_init(pthread_mutex_t *, const pthread_mutexattr_t *), pthread_mutex_destroy(pthread_mutex_t *);
int pthread_mutex_lock(pthread_mutex_t *), pthread_mutex_trylock(pthread_mutex_t *), pthread_mutex_unlock(pthread_mutex_t *);
int pthread_mutex_timedlock(pthread_mutex_t *, const struct timespec *);
int pthread_mutex_getprioceiling(const pthread_mutex_t *, int *), pthread_mutex_setprioceiling(pthread_mutex_t *, int, int *);
int pthread_mutexattr_init(pthread_mutexattr_t *), pthread_mutexattr_destroy(pthread_mutexattr_t *);
int pthread_mutexattr_settype(pthread_mutexattr_t *, int), pthread_mutexattr_gettype(const pthread_mutexattr_t *, int *);
int pthread_mutexattr_setpshared(pthread_mutexattr_t *, int), pthread_mutexattr_getpshared(const pthread_mutexattr_t *, int *);
int pthread_mutexattr_setprotocol(pthread_mutexattr_t *, int), pthread_mutexattr_getprotocol(const pthread_mutexattr_t *, int *);
int pthread_mutexattr_setprioceiling(pthread_mutexattr_t *, int), pthread_mutexattr_getprioceiling(const pthread_mutexattr_t *, int *);

int pthread_cond_init(pthread_cond_t *, const pthread_condattr_t *), pthread_cond_destroy(pthread_cond_t *);
int pthread_mutex_consistent(pthread_mutex_t *);
int pthread_mutexattr_setrobust(pthread_mutexattr_t *, int), pthread_mutexattr_getrobust(const pthread_mutexattr_t *, int *);
int pthread_cond_clockwait(pthread_cond_t *, pthread_mutex_t *, clockid_t, const struct timespec *);
int pthread_mutex_clocklock(pthread_mutex_t *, clockid_t, const struct timespec *);
int pthread_rwlock_clockrdlock(pthread_rwlock_t *, clockid_t, const struct timespec *), pthread_rwlock_clockwrlock(pthread_rwlock_t *, clockid_t, const struct timespec *);
int pthread_cond_wait(pthread_cond_t *, pthread_mutex_t *), pthread_cond_timedwait(pthread_cond_t *, pthread_mutex_t *, const struct timespec *);
int pthread_cond_signal(pthread_cond_t *), pthread_cond_broadcast(pthread_cond_t *);
int pthread_condattr_init(pthread_condattr_t *), pthread_condattr_destroy(pthread_condattr_t *);
int pthread_condattr_setclock(pthread_condattr_t *, clockid_t), pthread_condattr_getclock(const pthread_condattr_t *, clockid_t *);
int pthread_condattr_setpshared(pthread_condattr_t *, int), pthread_condattr_getpshared(const pthread_condattr_t *, int *);

int pthread_rwlock_init(pthread_rwlock_t *, const pthread_rwlockattr_t *), pthread_rwlock_destroy(pthread_rwlock_t *);
int pthread_rwlock_rdlock(pthread_rwlock_t *), pthread_rwlock_tryrdlock(pthread_rwlock_t *), pthread_rwlock_timedrdlock(pthread_rwlock_t *, const struct timespec *);
int pthread_rwlock_wrlock(pthread_rwlock_t *), pthread_rwlock_trywrlock(pthread_rwlock_t *), pthread_rwlock_timedwrlock(pthread_rwlock_t *, const struct timespec *);
int pthread_rwlock_unlock(pthread_rwlock_t *);
int pthread_rwlockattr_init(pthread_rwlockattr_t *), pthread_rwlockattr_destroy(pthread_rwlockattr_t *);
int pthread_rwlockattr_setpshared(pthread_rwlockattr_t *, int), pthread_rwlockattr_getpshared(const pthread_rwlockattr_t *, int *);

int pthread_barrier_init(pthread_barrier_t *, const pthread_barrierattr_t *, unsigned), pthread_barrier_destroy(pthread_barrier_t *), pthread_barrier_wait(pthread_barrier_t *);
int pthread_barrierattr_init(pthread_barrierattr_t *), pthread_barrierattr_destroy(pthread_barrierattr_t *);
int pthread_barrierattr_setpshared(pthread_barrierattr_t *, int), pthread_barrierattr_getpshared(const pthread_barrierattr_t *, int *);
int pthread_spin_init(pthread_spinlock_t *, int), pthread_spin_destroy(pthread_spinlock_t *);
int pthread_spin_lock(pthread_spinlock_t *), pthread_spin_trylock(pthread_spinlock_t *), pthread_spin_unlock(pthread_spinlock_t *);
#endif
