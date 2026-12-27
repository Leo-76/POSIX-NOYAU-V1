/* Complements POSIX.1-2001 de la mini bibliotheque */
#include <libc.h>
#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)

int clock_gettime(clockid_t h, struct timespec *t)
{
    if (h < 1000) return S2(clock_gettime, h, t);
    int r = S2(fil_temps, h - 1000, t);
    if (r && errno == ESRCH) errno = EINVAL;
    return r;
}
int clock_settime(clockid_t h, const struct timespec *t) { return S2(clock_settime, h, t); }
int clock_getres(clockid_t h, struct timespec *t) { return S2(clock_getres, h, t); }
/* rend le numero d'erreur et ne touche pas errno */
int clock_nanosleep(clockid_t h, int f, const struct timespec *d, struct timespec *reste)
{
    int avant = errno, e = 0;
    struct timespec t = *d, ici;
    if ((h != CLOCK_REALTIME && h != CLOCK_MONOTONIC) || d->tv_nsec < 0 || d->tv_nsec >= 1000000000) return EINVAL;
    if ((f & TIMER_ABSTIME) && h == CLOCK_REALTIME) {
        if (syscall(SYS_nanosleep, (long)d, 0, 1)) e = errno;
        errno = avant;
        return e;
    }
    if (f & TIMER_ABSTIME) {
        clock_gettime(h, &ici);
        t.tv_sec -= ici.tv_sec; t.tv_nsec -= ici.tv_nsec;
        if (t.tv_nsec < 0) t.tv_sec--, t.tv_nsec += 1000000000;
        if (t.tv_sec < 0) return 0;
        reste = NULL;
    }
    if (nanosleep(&t, reste)) e = errno;
    errno = avant;
    return e;
}
int gettimeofday(struct timeval *t, void *fuseau) { return syscall(SYS_gettimeofday, (long)t, 0, 0); }

int killpg(pid_t g, int s) { if (g < 0) { errno = EINVAL; return -1; } return kill(g ? -g : 0, s); }
static int un_masque(int s, sigset_t *m) { sigemptyset(m); return sigaddset(m, s); }
int sighold(int s) { sigset_t m; return un_masque(s, &m) ? -1 : sigprocmask(SIG_BLOCK, &m, NULL); }
int sigrelse(int s) { sigset_t m; return un_masque(s, &m) ? -1 : sigprocmask(SIG_UNBLOCK, &m, NULL); }
int sigignore(int s) { return signal(s, SIG_IGN) == SIG_ERR ? -1 : 0; }
int sigpause(int s)
{
    sigset_t m;
    if (sigprocmask(SIG_BLOCK, NULL, &m) || sigdelset(&m, s)) return -1;
    return sigsuspend(&m);
}
sighandler_t sigset(int s, sighandler_t h)
{
    sigset_t m, avant;
    struct sigaction a = { h, 0, 0, 0 }, o;
    if (un_masque(s, &m) || sigprocmask(SIG_BLOCK, NULL, &avant)) return SIG_ERR;
    if (sigaction(s, h == SIG_HOLD ? NULL : &a, &o)) return SIG_ERR;
    if (sigprocmask(h == SIG_HOLD ? SIG_BLOCK : SIG_UNBLOCK, &m, NULL)) return SIG_ERR;
    return sigismember(&avant, s) ? SIG_HOLD : o.sa_handler;
}
pid_t setpgrp(void) { setpgid(0, 0); return getpgrp(); }

static int bas(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        int d = bas((unsigned char)*a) - bas((unsigned char)*b);
        if (d || !*a) return d;
    }
    return 0;
}
int strcasecmp(const char *a, const char *b) { return strncasecmp(a, b, (size_t)-1); }
int ffs(int v) { return __builtin_ffs(v); }
static long a_la_position(long n, int f, const void *b, size_t t, off_t o)
{
    long r;
    register long r10 __asm__("r10") = o;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"((long)f), "S"(b), "d"(t), "r"(r10) : "memory");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
ssize_t pread(int f, void *b, size_t n, off_t o) { return a_la_position(SYS_pread, f, b, n, o); }
ssize_t pwrite(int f, const void *b, size_t n, off_t o) { return a_la_position(SYS_pwrite, f, b, n, o); }
int clock_getcpuclockid(pid_t p, clockid_t *h)
{
    if (p && p != getpid()) return kill(p, 0) ? ESRCH : EPERM;
    *h = CLOCK_PROCESS_CPUTIME_ID;
    return 0;
}
int seteuid(uid_t u) { return syscall(SYS_setreuid_effectif, u, 0, 0); }
int setegid(gid_t g) { return syscall(SYS_setreuid_effectif, g, 1, 0); }
int mkstemp(char *m)
{
    size_t n = strlen(m);
    if (n < 6 || strcmp(m + n - 6, "XXXXXX")) { errno = EINVAL; return -1; }
    static unsigned compte;
    for (int essai = 0; essai < 100; essai++) {
        snprintf(m + n - 6, 7, "%03d%03u", (int)(getpid() % 1000), compte++ % 1000);
        int f = open(m, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (f >= 0 || errno != EEXIST) return f;
    }
    return -1;
}
int getpagesize(void) { return PAGE_TAILLE; }
static int synchro(int f) { struct stat s; __point_annulation(); if (fstat(f, &s)) return -1; if (!S_ISREG(s.st_mode) && !S_ISDIR(s.st_mode)) { errno = EINVAL; return -1; } return syscall(SYS_sync, 0, 0, 0); }
int fsync(int f) { return synchro(f); }
int fdatasync(int f) { return synchro(f); }
void sync(void) { syscall(SYS_sync, 0, 0, 0); }

#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))
int sigaltstack(const stack_t *n, stack_t *a) { return S2(sigaltstack, n, a); }
int sigtimedwait(const sigset_t *s, siginfo_t *i, const struct timespec *t) { __entre_point(); int r = S3(sigtimedwait, s, i, t); __sort_point(); return r; }
int sigwaitinfo(const sigset_t *s, siginfo_t *i) { return sigtimedwait(s, i, NULL); }
int sigwait(const sigset_t *s, int *sig)
{
    int avant = errno, n;
    while ((n = sigtimedwait(s, NULL, NULL)) < 0 && errno == EINTR) { }
    int e = n < 0 ? errno : 0;
    errno = avant;
    if (!e) *sig = n;
    return e;
}
int sigqueue(pid_t p, int s, const union sigval v)
{
    siginfo_t i; memset(&i, 0, sizeof i); i.si_value = v;
    return S3(sigqueue, p, s, &i);
}
int timer_create(clockid_t h, struct sigevent *e, timer_t *t) { return S3(timer_create, h, e, t); }
int timer_settime(timer_t t, int f, const struct itimerspec *v, struct itimerspec *a)
{
    return S3(timer_settime, (unsigned)t | (long)f << 32, v, a);
}
int timer_gettime(timer_t t, struct itimerspec *v) { return S2(timer_gettime, t, v); }
int timer_getoverrun(timer_t t) { return S1(timer_getoverrun, t); }
int timer_delete(timer_t t) { return S1(timer_delete, t); }

int pselect(int n, fd_set *l, fd_set *e, fd_set *x, const struct timespec *d, const sigset_t *m)
{
    struct sel s = { n, (unsigned long *)l, (unsigned long *)e, (unsigned long *)x, d, m };
    __entre_point(); int r = S1(select, &s); __sort_point();
    return r;
}
int select(int n, fd_set *l, fd_set *e, fd_set *x, struct timeval *d)
{
    struct timespec t;
    if (d) {
        if (d->tv_sec < 0 || d->tv_usec < 0) { errno = EINVAL; return -1; }
        t.tv_sec = d->tv_sec + d->tv_usec / 1000000; t.tv_nsec = d->tv_usec % 1000000 * 1000;
    }
    return pselect(n, l, e, x, d ? &t : NULL, NULL);
}
int sched_yield(void) { return S1(sched_yield, 0); }
int sched_get_priority_max(int p) { return S1(sched_get_priority_max, p); }
int sched_get_priority_min(int p) { return S1(sched_get_priority_min, p); }
int sched_getscheduler(pid_t p) { return S1(sched_getscheduler, p); }
int sched_getparam(pid_t p, struct sched_param *s) { return S2(sched_getparam, p, s); }
int sched_setparam(pid_t p, const struct sched_param *s) { return S2(sched_setparam, p, s); }
int sched_setscheduler(pid_t p, int o, const struct sched_param *s) { return S3(sched_setscheduler, p, o, s); }
int sched_rr_get_interval(pid_t p, struct timespec *t) { return S2(sched_rr_get_interval, p, t); }
