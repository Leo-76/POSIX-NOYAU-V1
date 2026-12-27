/* Semaphores POSIX : un compteur et un futex ; nommes, ils vivent dans /dev/sem */
#ifndef SEMAPHORE_H
#define SEMAPHORE_H
#include "libc.h"
typedef struct { u32 valeur, attentes, partage, magie; } sem_t;
#define SEM_FAILED ((sem_t *)0)
#define SEM_VALUE_MAX 32767
#define SEM_NSEMS_MAX 256
int sem_init(sem_t *, int, unsigned), sem_destroy(sem_t *);
int sem_clockwait(sem_t *, clockid_t, const struct timespec *);
int sem_wait(sem_t *), sem_trywait(sem_t *), sem_timedwait(sem_t *, const struct timespec *), sem_post(sem_t *);
int sem_getvalue(sem_t *, int *);
sem_t *sem_open(const char *, int, ...); int sem_close(sem_t *), sem_unlink(const char *);
#endif
