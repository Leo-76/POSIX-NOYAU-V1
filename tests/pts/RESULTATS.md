# posixtestsuite 1.5.2 sur POSIX-NOYAU (QEMU)

1673 programmes.

| etape | construits | PASS | FAIL | UNRESOLVED | delai |
|---|--:|--:|--:|--:|--:|
| 1 (depart) | 294 | 237 | 1 | 2 | 0 |
| 2 (bibliotheque, horloges) | 471 | 403 | 6 | 11 | 0 |
| 3 (signaux, minuteurs, select) | 741 | 646 | 12 | 15 | 1 |
| 5 (memoire partagee, fils) | 1242 | 1093 | 23 | 39 | 1 |
| 6 (semaphores, messages, aio) | 1634 | 1395 | 75 | 48 | 1 |
| 8 (shell, utilitaires, disque) | 1634 | 1399 | 69 | 48 | 3 |

## Ce qui manque (premiere cause par fichier)

| cause | nombre |
|---|--:|
| fonction absente de la bibliotheque | 17 |
| declaration, type ou constante manquante | 10 |
| en-tete absent : sys/resource.h | 5 |
| en-tete absent : sys/ipc.h | 2 |
| en-tete absent : features.h | 2 |
| en-tete absent : langinfo.h | 2 |
| en-tete absent : nl_types.h | 1 |

## En echec ou non resolus

- aio_cancel/3-1 : delai
- aio_error/3-1 : FAIL
- aio_fsync/4-2 : FAIL
- aio_read/8-1 : FAIL
- aio_return/1-1 : FAIL
- aio_return/2-1 : FAIL
- aio_return/3-2 : FAIL
- aio_return/4-1 : FAIL
- aio_suspend/1-1 : UNRESOLVED
- aio_suspend/4-1 : UNRESOLVED
- aio_suspend/6-1 : UNRESOLVED
- aio_suspend/7-1 : UNRESOLVED
- aio_suspend/8-1 : UNRESOLVED
- aio_suspend/9-1 : UNRESOLVED
- aio_write/6-1 : FAIL
- asctime/1-1 : FAIL
- clock_gettime/8-1 : FAIL
- clock_gettime/8-2 : FAIL
- clock_nanosleep/1-5 : FAIL
- clock_settime/4-1 : FAIL
- clock_settime/4-2 : FAIL
- clock_settime/7-1 : FAIL
- clock_settime/7-2 : FAIL
- fork/18-1 : UNRESOLVED
- lio_listio/14-1 : FAIL
- lio_listio/6-1 : FAIL
- mlockall/3-6 : FAIL
- mlockall/3-7 : UNRESOLVED
- mmap/1-2 : UNRESOLVED
- mmap/11-4 : FAIL
- mmap/11-5 : FAIL
- mmap/28-1 : FAIL
- mmap/31-1 : FAIL
- nanosleep/3-2 : FAIL
- pthread_cond_destroy/2-1 : FAIL
- pthread_cond_timedwait/2-5 : UNRESOLVED
- pthread_condattr_destroy/4-1 : signal 11
- pthread_condattr_getpshared/1-1 : UNRESOLVED
- pthread_condattr_getpshared/1-2 : UNRESOLVED
- pthread_condattr_getpshared/2-1 : UNRESOLVED
- pthread_condattr_init/1-1 : UNRESOLVED
- pthread_condattr_setpshared/1-1 : UNRESOLVED
- pthread_condattr_setpshared/1-2 : UNRESOLVED
- pthread_condattr_setpshared/2-1 : UNRESOLVED
- pthread_create/1-5 : delai
- pthread_create/3-2 : FAIL
- pthread_create/8-1 : FAIL
- pthread_create/8-2 : FAIL
- pthread_exit/4-1 : UNRESOLVED
- pthread_exit/5-1 : UNRESOLVED
- pthread_getschedparam/1-3 : FAIL
- pthread_mutex_getprioceiling/1-1 : FAIL
- pthread_mutexattr_destroy/4-1 : signal 11
- pthread_mutexattr_getpshared/1-1 : UNRESOLVED
- pthread_mutexattr_getpshared/1-2 : UNRESOLVED
- pthread_mutexattr_getpshared/1-3 : UNRESOLVED
- pthread_mutexattr_getpshared/3-1 : UNRESOLVED
- pthread_mutexattr_init/1-1 : UNRESOLVED
- pthread_mutexattr_setpshared/1-2 : UNRESOLVED
- pthread_mutexattr_setpshared/2-1 : UNRESOLVED
- pthread_mutexattr_setpshared/2-2 : UNRESOLVED
- pthread_mutexattr_setpshared/3-1 : UNRESOLVED
- pthread_mutexattr_setpshared/3-2 : UNRESOLVED
- pthread_rwlock_rdlock/2-3 : FAIL
- pthread_rwlock_timedrdlock/6-2 : UNRESOLVED
- pthread_rwlock_timedwrlock/6-2 : UNRESOLVED
- pthread_rwlock_unlock/3-1 : FAIL
- sched_getparam/6-1 : FAIL
- sched_getscheduler/7-1 : FAIL
- sched_setparam/2-1 : UNRESOLVED
- sched_setparam/2-2 : UNRESOLVED
- sem_init/7-1 : FAIL
- sem_unlink/3-1 : FAIL
- shm_open/39-2 : FAIL
- shm_unlink/10-2 : FAIL
- shm_unlink/9-1 : FAIL
- sigaction/16-1 : FAIL
- sigaction/16-10 : FAIL
- sigaction/16-11 : FAIL
- sigaction/16-12 : FAIL
- sigaction/16-13 : FAIL
- sigaction/16-14 : FAIL
- sigaction/16-15 : FAIL
- sigaction/16-16 : FAIL
- sigaction/16-17 : FAIL
- sigaction/16-18 : FAIL
- sigaction/16-19 : FAIL
- sigaction/16-2 : FAIL
- sigaction/16-20 : FAIL
- sigaction/16-21 : FAIL
- sigaction/16-22 : FAIL
- sigaction/16-23 : FAIL
- sigaction/16-24 : FAIL
- sigaction/16-25 : FAIL
- sigaction/16-26 : FAIL
- sigaction/16-3 : FAIL
- sigaction/16-4 : FAIL
- sigaction/16-5 : FAIL
- sigaction/16-6 : FAIL
- sigaction/16-7 : FAIL
- sigaction/16-8 : FAIL
- sigaction/16-9 : FAIL
- sigaddset/1-core-buildonly : UNRESOLVED
- sigaddset/4-core-buildonly : UNRESOLVED
- sigaltstack/9-1 : UNRESOLVED
- sigaltstack/9-buildonly : FAIL
- sigdelset/1-core-buildonly : UNRESOLVED
- sigdelset/4-core-buildonly : UNRESOLVED
- sighold/3-core-buildonly : UNRESOLVED
- sigignore/5-core-buildonly : UNRESOLVED
- sigismember/5-core-buildonly : UNRESOLVED
- sigprocmask/17-core-buildonly : UNRESOLVED
- sigrelse/3-core-buildonly : UNRESOLVED
- sigset/6-1 : UNRESOLVED
- sigset/7-1 : UNRESOLVED
- sigset/8-1 : FAIL
- timer_create/10-1 : UNRESOLVED
- timer_create/11-1 : UNRESOLVED
- timer_getoverrun/2-2 : FAIL
- timer_getoverrun/2-3 : FAIL
- timer_gettime/1-4 : UNRESOLVED
- timer_settime/2-1 : delai
