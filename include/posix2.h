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
/* limites des entiers, constantes et formats de stdint.h et inttypes.h (modele LP64) */
#define SIZE_MAX 18446744073709551615UL
#define INTPTR_MAX INT64_MAX
#define INTPTR_MIN INT64_MIN
#define UINTPTR_MAX UINT64_MAX
#define INTMAX_MAX INT64_MAX
#define INTMAX_MIN INT64_MIN
#define UINTMAX_MAX UINT64_MAX
#define PTRDIFF_MAX INT64_MAX
#define PTRDIFF_MIN INT64_MIN
#define INT8_C(c) c
#define INT16_C(c) c
#define INT32_C(c) c
#define INT64_C(c) c ## L
#define UINT8_C(c) c
#define UINT16_C(c) c
#define UINT32_C(c) c ## U
#define UINT64_C(c) c ## UL
#define INTMAX_C(c) c ## L
#define UINTMAX_C(c) c ## UL
#define PRId8 "hh" "d"
#define PRIi8 "hh" "i"
#define PRIo8 "hh" "o"
#define PRIu8 "hh" "u"
#define PRIx8 "hh" "x"
#define PRIX8 "hh" "X"
#define SCNd8 "hh" "d"
#define SCNi8 "hh" "i"
#define SCNo8 "hh" "o"
#define SCNu8 "hh" "u"
#define SCNx8 "hh" "x"
#define PRId16 "h" "d"
#define PRIi16 "h" "i"
#define PRIo16 "h" "o"
#define PRIu16 "h" "u"
#define PRIx16 "h" "x"
#define PRIX16 "h" "X"
#define SCNd16 "h" "d"
#define SCNi16 "h" "i"
#define SCNo16 "h" "o"
#define SCNu16 "h" "u"
#define SCNx16 "h" "x"
#define PRId32 "" "d"
#define PRIi32 "" "i"
#define PRIo32 "" "o"
#define PRIu32 "" "u"
#define PRIx32 "" "x"
#define PRIX32 "" "X"
#define SCNd32 "" "d"
#define SCNi32 "" "i"
#define SCNo32 "" "o"
#define SCNu32 "" "u"
#define SCNx32 "" "x"
#define PRId64 "l" "d"
#define PRIi64 "l" "i"
#define PRIo64 "l" "o"
#define PRIu64 "l" "u"
#define PRIx64 "l" "x"
#define PRIX64 "l" "X"
#define SCNd64 "l" "d"
#define SCNi64 "l" "i"
#define SCNo64 "l" "o"
#define SCNu64 "l" "u"
#define SCNx64 "l" "x"
#define PRIdMAX "l" "d"
#define PRIiMAX "l" "i"
#define PRIoMAX "l" "o"
#define PRIuMAX "l" "u"
#define PRIxMAX "l" "x"
#define PRIXMAX "l" "X"
#define SCNdMAX "l" "d"
#define SCNiMAX "l" "i"
#define SCNoMAX "l" "o"
#define SCNuMAX "l" "u"
#define SCNxMAX "l" "x"
#define PRIdPTR "l" "d"
#define PRIiPTR "l" "i"
#define PRIoPTR "l" "o"
#define PRIuPTR "l" "u"
#define PRIxPTR "l" "x"
#define PRIXPTR "l" "X"
#define SCNdPTR "l" "d"
#define SCNiPTR "l" "i"
#define SCNoPTR "l" "o"
#define SCNuPTR "l" "u"
#define SCNxPTR "l" "x"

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
#define _SC_NPROCESSORS_CONF 300   /* le noyau n'utilise qu'un processeur */
#define _SC_NPROCESSORS_ONLN 301

int clock_getcpuclockid(pid_t, clockid_t *);
void flockfile(FILE *), funlockfile(FILE *); int ftrylockfile(FILE *);
int strcasecmp(const char *, const char *), strncasecmp(const char *, const char *, size_t);
int ffs(int);
/* complements */
void _Exit(int) __attribute__((noreturn)); pid_t _Fork(void);
int at_quick_exit(void (*)(void)); void quick_exit(int) __attribute__((noreturn));
void *aligned_alloc(size_t, size_t), *reallocarray(void *, size_t, size_t);
char *secure_getenv(const char *); int putenv(char *);
long random(void); void srandom(unsigned); char *initstate(unsigned, char *, size_t), *setstate(char *);
int rand_r(unsigned *);
double drand48(void), erand48(unsigned short [3]); long lrand48(void), nrand48(unsigned short [3]), mrand48(void), jrand48(unsigned short [3]);
void srand48(long), lcong48(unsigned short [7]); unsigned short *seed48(unsigned short [3]);
long a64l(const char *); char *l64a(long);
int mblen(const char *, size_t), mbtowc(__WCHAR_TYPE__ *, const char *, size_t), wctomb(char *, __WCHAR_TYPE__);
size_t mbstowcs(__WCHAR_TYPE__ *, const char *, size_t), wcstombs(char *, const __WCHAR_TYPE__ *, size_t);
void qsort_r(void *, size_t, size_t, int (*)(const void *, const void *, void *), void *);
typedef struct { intmax_t quot, rem; } imaxdiv_t;
intmax_t imaxabs(intmax_t), strtoimax(const char *, char **, int); imaxdiv_t imaxdiv(intmax_t, intmax_t);
uintmax_t strtoumax(const char *, char **, int);
void *memmem(const void *, size_t, const void *, size_t);
int ffsl(long), ffsll(long long);
int strerror_r(int, char *, size_t);
#define SIG2STR_MAX 16
int sig2str(int, char *), str2sig(const char *, int *);
void swab(const void *, void *, ssize_t);
#define TIME_UTC 1
int timespec_get(struct timespec *, int);
extern long timezone; extern int daylight, getdate_err;
struct tm *getdate(const char *);
int mkostemp(char *, int);
#define _CS_PATH 0
size_t confstr(int, char *, size_t);
int getc_unlocked(FILE *), getchar_unlocked(void), putc_unlocked(int, FILE *), putchar_unlocked(int);
int fseeko(FILE *, off_t, int); off_t ftello(FILE *);
int vdprintf(int, const char *, va_list), vscanf(const char *, va_list), vfscanf(FILE *, const char *, va_list);
#define F_ULOCK 0
#define F_LOCK 1
#define F_TLOCK 2
#define F_TEST 3
int lockf(int, int, off_t);
long gethostid(void); pid_t tcgetsid(int); int ttyname_r(int, char *, size_t);
long telldir(DIR *); void seekdir(DIR *, long);
int readdir_r(DIR *, struct dirent *, struct dirent **);
typedef unsigned short reclen_t;
struct posix_dent { ino_t d_ino; reclen_t d_reclen; unsigned char d_type; char d_name[]; };
enum { DT_UNKNOWN = 0, DT_FIFO = 1, DT_CHR = 2, DT_DIR = 4, DT_BLK = 6, DT_REG = 8, DT_LNK = 10, DT_SOCK = 12 };
ssize_t posix_getdents(int, void *, size_t, int);
int posix_close(int, int);
#define POSIX_CLOSE_RESTART 1
int utimes(const char *, const struct timeval [2]);
#endif
