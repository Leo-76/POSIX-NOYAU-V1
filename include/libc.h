/* Mini bibliotheque C des programmes de POSIX-NOYAU */
#ifndef LIBC_H
#define LIBC_H
#include "abi.h"
#define NULL ((void *)0)
#define EOF (-1)
typedef __builtin_va_list va_list;
#define va_start(a, b) __builtin_va_start(a, b)
#define va_copy(a, b) __builtin_va_copy(a, b)
#define va_arg(a, t) __builtin_va_arg(a, t)
#define va_end(a) __builtin_va_end(a)
int *__errno_location(void);
#define errno (*__errno_location())
extern char **environ;
/* interne : appel brut, futex, verrous, points d'annulation */
long __brut(long, long, long, long); int __futex(u32 *, int, u32, const struct timespec *);
void __verrou(u32 *), __deverrou(u32 *); void __point_annulation(void), __entre_point(void), __sort_point(void);
void __init_fil(void), __fils_apres_fork(void), __crochets_fork(int), __aio_apres_fork(void) __attribute__((weak)), __verrous_apres_fork(void), __flux_apres_fork(void);
int __nom_objet(const char *, const char *, char *), __reste(int, const struct timespec *, struct timespec *);
#define PAGE_TAILLE 4096

long syscall(long n, long a, long b, long c);
ssize_t read(int, void *, size_t); ssize_t write(int, const void *, size_t);
int open(const char *, int, ...); int close(int); off_t lseek(int, off_t, int); int pipe(int *);
int dup(int); int dup2(int, int); int fcntl(int, int, ...); int ftruncate(int, off_t);
int stat(const char *, struct stat *); int fstat(int, struct stat *); int access(const char *, int);
int chroot(const char *); int chdir(const char *); char *getcwd(char *, size_t); int mkdir(const char *, mode_t); int rmdir(const char *);
int link(const char *, const char *); int symlink(const char *, const char *); ssize_t readlink(const char *, char *, size_t);
int lstat(const char *, struct stat *); int lchown(const char *, uid_t, gid_t); char *realpath(const char *, char *);
int unlink(const char *); int rename(const char *, const char *);
int chmod(const char *, mode_t); int fchmod(int, mode_t); int chown(const char *, uid_t, gid_t); mode_t umask(mode_t);
int mknod(const char *, mode_t, u64); int mkfifo(const char *, mode_t); int utime(const char *, const struct utimbuf *);
pid_t fork(void); int execve(const char *, char *const[], char *const[]); int execv(const char *, char *const[]);
int execvp(const char *, char *const[]); int execlp(const char *, const char *, ...);
void _exit(int) __attribute__((noreturn)); void exit(int) __attribute__((noreturn)); int atexit(void (*)(void));
pid_t wait(int *); pid_t waitpid(pid_t, int *, int);
pid_t getpid(void), getppid(void), getpgrp(void), getpgid(pid_t), getsid(pid_t), setsid(void); int setpgid(pid_t, pid_t);
uid_t getuid(void), geteuid(void); gid_t getgid(void), getegid(void); int setuid(uid_t), setgid(gid_t);
int kill(pid_t, int); int raise(int); unsigned alarm(unsigned); int pause(void); unsigned sleep(unsigned); int usleep(unsigned);
int nanosleep(const struct timespec *, struct timespec *);
int sigaction(int, const struct sigaction *, struct sigaction *); sighandler_t signal(int, sighandler_t);
int sigprocmask(int, const sigset_t *, sigset_t *); int sigpending(sigset_t *); int sigsuspend(const sigset_t *);
int sigemptyset(sigset_t *), sigfillset(sigset_t *), sigaddset(sigset_t *, int), sigdelset(sigset_t *, int), sigismember(const sigset_t *, int);
int tcgetattr(int, struct termios *); int tcsetattr(int, int, const struct termios *);
int tcgetwinsize(int, struct winsize *); int tcsetwinsize(int, const struct winsize *);
pid_t tcgetpgrp(int); int tcsetpgrp(int, pid_t); int isatty(int);
int uname(struct utsname *); time_t time(time_t *); clock_t times(struct tms *);
void *sbrk(long);
int daemon(int, int);
extern char *__nom_prog;                     /* argv[0], range par crt0 */

typedef struct { int fd; struct dirent d; } DIR;
DIR *opendir(const char *); struct dirent *readdir(DIR *); int closedir(DIR *); void rewinddir(DIR *);

size_t strlen(const char *); int strcmp(const char *, const char *); int strncmp(const char *, const char *, size_t);
char *strcpy(char *, const char *); char *strcat(char *, const char *); char *strchr(const char *, int);
char *strrchr(const char *, int); char *strstr(const char *, const char *); char *strdup(const char *); char *strndup(const char *, size_t);
char *strsep(char **, const char *), *strcasestr(const char *, const char *);
void *memcpy(void *, const void *, size_t); void *memset(void *, int, size_t); void *memmove(void *, const void *, size_t);
int memcmp(const void *, const void *, size_t);
int isdigit(int), isalpha(int), isalnum(int), isspace(int);
void *malloc(size_t); void free(void *); void *calloc(size_t, size_t); void *realloc(void *, size_t);
long strtol(const char *, char **, int); int atoi(const char *);
float strtof(const char *, char **); double strtod(const char *, char **); long double strtold(const char *, char **); double atof(const char *);
char *getenv(const char *); int setenv(const char *, const char *, int); int unsetenv(const char *);
int vsnprintf(char *, size_t, const char *, va_list); int snprintf(char *, size_t, const char *, ...);
int printf(const char *, ...); int dprintf(int, const char *, ...); int puts(const char *); int putchar(int);
void perror(const char *); char *strerror(int);
#define FNM_NOMATCH 1
#define FNM_PATHNAME 1
#define FNM_NOESCAPE 2
#define FNM_PERIOD 4
int fnmatch(const char *, const char *, int);
#define CHAR_BIT 8
#define SCHAR_MIN (-128)
#define SCHAR_MAX 127
#define UCHAR_MAX 255
#define CHAR_MIN SCHAR_MIN
#define CHAR_MAX SCHAR_MAX
#define SHRT_MIN (-32768)
#define SHRT_MAX 32767
#define USHRT_MAX 65535
#define INT_MAX 2147483647
#define INT_MIN (-INT_MAX - 1)
#define UINT_MAX 4294967295U
#define LONG_MAX 9223372036854775807L
#define LONG_MIN (-LONG_MAX - 1)
#define ULONG_MAX 18446744073709551615UL
#define SSIZE_MAX LONG_MAX
#define _POSIX_NAME_MAX 14
#define _POSIX_PATH_MAX 256
#define _POSIX_OPEN_MAX 20
#define _POSIX_CHILD_MAX 25
#define _POSIX_SEM_NSEMS_MAX 256
#define _POSIX_SEM_VALUE_MAX 32767
#define _POSIX_MQ_PRIO_MAX 32
#define _POSIX_AIO_LISTIO_MAX 2
#define _POSIX_AIO_MAX 1
int seteuid(uid_t), setegid(gid_t), mkstemp(char *), nice(int);
#include "posix.h"
#include "posix2.h"

/* conseils et reservations */
enum { POSIX_FADV_NORMAL, POSIX_FADV_SEQUENTIAL, POSIX_FADV_RANDOM, POSIX_FADV_WILLNEED, POSIX_FADV_DONTNEED, POSIX_FADV_NOREUSE };
enum { POSIX_MADV_NORMAL, POSIX_MADV_SEQUENTIAL, POSIX_MADV_RANDOM, POSIX_MADV_WILLNEED, POSIX_MADV_DONTNEED };
int posix_fadvise(int, off_t, off_t, int), posix_fallocate(int, off_t, off_t);
int posix_madvise(void *, size_t, int), posix_memalign(void **, size_t, size_t);

/* appels relatifs a un repertoire ouvert */
int openat(int, const char *, int, ...), mkdirat(int, const char *, mode_t), mknodat(int, const char *, mode_t, unsigned), mkfifoat(int, const char *, mode_t);
int fstatat(int, const char *, struct stat *, int), unlinkat(int, const char *, int), renameat(int, const char *, int, const char *);
int linkat(int, const char *, int, const char *, int), symlinkat(const char *, int, const char *);
ssize_t readlinkat(int, const char *, char *, size_t);
int fchownat(int, const char *, uid_t, gid_t, int), fchmodat(int, const char *, mode_t, int), faccessat(int, const char *, int, int);
int utimensat(int, const char *, const struct timespec[2], int), futimens(int, const struct timespec[2]), fchdir(int);
int dirfd(DIR *); DIR *fdopendir(int);
int scandir(const char *, struct dirent ***, int (*)(const struct dirent *), int (*)(const struct dirent **, const struct dirent **));
int alphasort(const struct dirent **, const struct dirent **);
size_t strnlen(const char *, size_t); char *stpcpy(char *, const char *), *stpncpy(char *, const char *, size_t);
void *memccpy(void *, const void *, int, size_t); int getsubopt(char **, char *const *, char **); char *mkdtemp(char *);
char *strsignal(int); void psignal(int, const char *), psiginfo(const siginfo_t *, const char *);
#define _toupper(c) ((c) - 'a' + 'A')     /* l'argument doit etre une minuscule */
#define _tolower(c) ((c) - 'A' + 'a')     /* l'argument doit etre une majuscule */
int toascii(int);
char *tempnam(const char *, const char *);
int siginterrupt(int, int);
#define _setjmp(e) setjmp(e)
#define _longjmp(e, v) longjmp(e, v)
int getloadavg(double v[], int n);
#endif
