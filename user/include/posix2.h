/* Complements POSIX.1-2001 : entiers, horloges, signaux, chaines */
#ifndef POSIX2_H
#define POSIX2_H
typedef signed char int8_t; typedef short int16_t; typedef int int32_t; typedef long int64_t;
typedef unsigned char uint8_t; typedef unsigned short uint16_t; typedef unsigned int uint32_t; typedef unsigned long uint64_t;
typedef long intptr_t, intmax_t; typedef unsigned long uintptr_t, uintmax_t;
#define INT8_MAX 127
#define INT8_MIN (-128)
#define INT16_MAX 32767
#define INT16_MIN (-32768)
#define INT32_MAX 2147483647
#define INT32_MIN (-INT32_MAX - 1)
#define INT64_MAX 9223372036854775807L
#define INT64_MIN (-INT64_MAX - 1)
#define UINT8_MAX 255
#define UINT16_MAX 65535
#define UINT32_MAX 4294967295U
#define UINT64_MAX 18446744073709551615UL

typedef int clockid_t; typedef int timer_t;
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
#define CLOCK_THREAD_CPUTIME_ID 3
int clock_gettime(clockid_t, struct timespec *), clock_settime(clockid_t, const struct timespec *);
int clock_getres(clockid_t, struct timespec *), clock_nanosleep(clockid_t, int, const struct timespec *, struct timespec *);
int gettimeofday(struct timeval *, void *);

typedef volatile int sig_atomic_t;
#define SIG_HOLD ((sighandler_t)2)
int killpg(pid_t, int), sighold(int), sigrelse(int), sigignore(int), sigpause(int);
sighandler_t sigset(int, sighandler_t);
pid_t setpgrp(void);
int sigaltstack(const stack_t *, stack_t *), sigqueue(pid_t, int, const union sigval);
int sigwait(const sigset_t *, int *), sigwaitinfo(const sigset_t *, siginfo_t *);
int sigtimedwait(const sigset_t *, siginfo_t *, const struct timespec *);

int timer_create(clockid_t, struct sigevent *, timer_t *), timer_delete(timer_t), timer_getoverrun(timer_t);
int timer_settime(timer_t, int, const struct itimerspec *, struct itimerspec *), timer_gettime(timer_t, struct itimerspec *);

#define FD_SETSIZE 1024
typedef struct { unsigned long fds_bits[16]; } fd_set;
#define FD_ZERO(s) memset((s), 0, sizeof(fd_set))
#define FD_SET(n, s) ((s)->fds_bits[(n) / 64] |= 1UL << ((n) % 64))
#define FD_CLR(n, s) ((s)->fds_bits[(n) / 64] &= ~(1UL << ((n) % 64)))
#define FD_ISSET(n, s) (((s)->fds_bits[(n) / 64] >> ((n) % 64)) & 1)
int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
int pselect(int, fd_set *, fd_set *, fd_set *, const struct timespec *, const sigset_t *);

int sched_yield(void), sched_get_priority_max(int), sched_get_priority_min(int), sched_getscheduler(pid_t);
int sched_getparam(pid_t, struct sched_param *), sched_setparam(pid_t, const struct sched_param *);
int sched_setscheduler(pid_t, int, const struct sched_param *), sched_rr_get_interval(pid_t, struct timespec *);

#define _POSIX_REALTIME_SIGNALS 200112L
#define _POSIX_TIMERS 200112L
#define _POSIX_MONOTONIC_CLOCK 200112L
#define _POSIX_PRIORITY_SCHEDULING 200112L
#define RTSIG_MAX (SIGRTMAX - SIGRTMIN + 1)
#define DELAYTIMER_MAX 2147483647
enum { _SC_REALTIME_SIGNALS = 100, _SC_TIMERS, _SC_MONOTONIC_CLOCK, _SC_PRIORITY_SCHEDULING, _SC_RTSIG_MAX, _SC_SIGQUEUE_MAX, _SC_TIMER_MAX, _SC_DELAYTIMER_MAX };

typedef unsigned long pthread_t; typedef unsigned pthread_key_t;
int pthread_kill(pthread_t, int), pthread_sigmask(int, const sigset_t *, sigset_t *);
#define PTHREAD_KEYS_MAX 128
#define PTHREAD_DESTRUCTOR_ITERATIONS 4
#define PTHREAD_STACK_MIN 16384
#define PTHREAD_THREADS_MAX 128
#define PAGESIZE 4096
#define PAGE_SIZE 4096
ssize_t pread(int, void *, size_t, off_t), pwrite(int, const void *, size_t, off_t);
int getpagesize(void), fsync(int), fdatasync(int); void sync(void);
#define _POSIX_THREADS 200112L
#define _POSIX_THREAD_SAFE_FUNCTIONS 200112L
#define _POSIX_THREAD_ATTR_STACKADDR 200112L
#define _POSIX_THREAD_ATTR_STACKSIZE 200112L
#define _POSIX_THREAD_PROCESS_SHARED 200112L
#define _POSIX_THREAD_PRIORITY_SCHEDULING 200112L
#define _POSIX_MAPPED_FILES 200112L
#define _POSIX_SHARED_MEMORY_OBJECTS 200112L
#define _POSIX_MEMORY_PROTECTION 200112L
#define _POSIX_MEMLOCK 200112L
#define _POSIX_MEMLOCK_RANGE 200112L
#define _POSIX_SYNCHRONIZED_IO 200112L
#define _POSIX_FSYNC 200112L
#define _POSIX_SEMAPHORES 200112L
#define _POSIX_MESSAGE_PASSING 200112L
#define _POSIX_ASYNCHRONOUS_IO 200112L
#define _POSIX_TIMEOUTS 200112L
#define _POSIX_BARRIERS 200112L
#define _POSIX_SPIN_LOCKS 200112L
#define _POSIX_READER_WRITER_LOCKS 200112L
#define _POSIX_CLOCK_SELECTION 200112L
#define _POSIX_CPUTIME 200112L
#define _POSIX_THREAD_CPUTIME 200112L
enum { _SC_THREADS = 200, _SC_MAPPED_FILES, _SC_SHARED_MEMORY_OBJECTS, _SC_MEMORY_PROTECTION, _SC_MEMLOCK, _SC_MEMLOCK_RANGE,
       _SC_PAGESIZE, _SC_THREAD_STACK_MIN, _SC_THREAD_THREADS_MAX, _SC_THREAD_KEYS_MAX, _SC_THREAD_DESTRUCTOR_ITERATIONS,
       _SC_THREAD_PRIORITY_SCHEDULING, _SC_THREAD_PROCESS_SHARED, _SC_BARRIERS, _SC_SPIN_LOCKS, _SC_READER_WRITER_LOCKS,
       _SC_TIMEOUTS, _SC_CLOCK_SELECTION, _SC_CPUTIME, _SC_THREAD_CPUTIME, _SC_SEMAPHORES, _SC_MESSAGE_PASSING,
       _SC_ASYNCHRONOUS_IO, _SC_FSYNC, _SC_SYNCHRONIZED_IO, _SC_SEM_NSEMS_MAX, _SC_SEM_VALUE_MAX, _SC_MQ_OPEN_MAX,
       _SC_MQ_PRIO_MAX, _SC_AIO_MAX, _SC_AIO_LISTIO_MAX, _SC_AIO_PRIO_DELTA_MAX, _SC_THREAD_SAFE_FUNCTIONS,
       _SC_THREAD_ATTR_STACKADDR, _SC_THREAD_ATTR_STACKSIZE };
#define _SC_PAGE_SIZE _SC_PAGESIZE

int clock_getcpuclockid(pid_t, clockid_t *);
void flockfile(FILE *), funlockfile(FILE *); int ftrylockfile(FILE *);
int strcasecmp(const char *, const char *), strncasecmp(const char *, const char *, size_t);
int ffs(int);
#endif
