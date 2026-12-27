/* complements : C11 (fils, char16_t), aleatoire, octets, chaines, flux, fichiers */
#include <libc.h>
#include <posix.h>
#include <pthread.h>
#include <semaphore.h>
#include <threads.h>
#include <uchar.h>
#include <endian.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/time.h>
#include <stddef.h>

/* ---------- ordre des octets ---------- */
#define ORDRE(n) uint##n##_t htobe##n(uint##n##_t v) { return __builtin_bswap##n(v); } uint##n##_t be##n##toh(uint##n##_t v) { return __builtin_bswap##n(v); } \
    uint##n##_t htole##n(uint##n##_t v) { return v; } uint##n##_t le##n##toh(uint##n##_t v) { return v; }
ORDRE(16) ORDRE(32) ORDRE(64)

/* ---------- threads.h ---------- */
static int c11(int e) { return !e ? thrd_success : e == EBUSY ? thrd_busy : e == ENOMEM || e == EAGAIN ? thrd_nomem : e == ETIMEDOUT ? thrd_timedout : thrd_error; }
struct depart { thrd_start_t f; void *a; };
static void *lance(void *p)
{
    struct depart d = *(struct depart *)p;
    free(p);
    return (void *)(long)d.f(d.a);
}
int thrd_create(thrd_t *t, thrd_start_t f, void *a)
{
    struct depart *d = malloc(sizeof *d);
    if (!d) return thrd_nomem;
    d->f = f; d->a = a;
    int e = pthread_create(t, NULL, lance, d);
    if (e) free(d);
    return c11(e);
}
int thrd_join(thrd_t t, int *r) { void *v; int e = pthread_join(t, &v); if (!e && r) *r = (int)(long)v; return c11(e); }
int thrd_detach(thrd_t t) { return c11(pthread_detach(t)); }
int thrd_equal(thrd_t a, thrd_t b) { return pthread_equal(a, b); }
thrd_t thrd_current(void) { return pthread_self(); }
void thrd_exit(int r) { pthread_exit((void *)(long)r); }
void thrd_yield(void) { sched_yield(); }
int thrd_sleep(const struct timespec *d, struct timespec *reste) { int avant = errno, r = nanosleep(d, reste); if (!r) return 0; r = errno == EINTR ? -1 : -2; errno = avant; return r; }
int mtx_init(mtx_t *m, int type)
{
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    if (type & mtx_recursive) pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    return c11(pthread_mutex_init(m, &a));
}
int mtx_lock(mtx_t *m) { return c11(pthread_mutex_lock(m)); }
int mtx_trylock(mtx_t *m) { return c11(pthread_mutex_trylock(m)); }
int mtx_unlock(mtx_t *m) { return c11(pthread_mutex_unlock(m)); }
int mtx_timedlock(mtx_t *m, const struct timespec *t) { return c11(pthread_mutex_timedlock(m, t)); }
void mtx_destroy(mtx_t *m) { pthread_mutex_destroy(m); }
int cnd_init(cnd_t *c) { return c11(pthread_cond_init(c, NULL)); }
int cnd_signal(cnd_t *c) { return c11(pthread_cond_signal(c)); }
int cnd_broadcast(cnd_t *c) { return c11(pthread_cond_broadcast(c)); }
int cnd_wait(cnd_t *c, mtx_t *m) { return c11(pthread_cond_wait(c, m)); }
int cnd_timedwait(cnd_t *c, mtx_t *m, const struct timespec *t) { return c11(pthread_cond_timedwait(c, m, t)); }
void cnd_destroy(cnd_t *c) { pthread_cond_destroy(c); }
int tss_create(tss_t *k, tss_dtor_t d) { return c11(pthread_key_create(k, d)); }
int tss_set(tss_t k, void *v) { return c11(pthread_setspecific(k, v)); }
void *tss_get(tss_t k) { return pthread_getspecific(k); }
void tss_delete(tss_t k) { pthread_key_delete(k); }
void call_once(once_flag *o, void (*f)(void)) { pthread_once(o, f); }

/* ---------- attentes sur l'horloge choisie : l'echeance est reportee sur l'horloge temps reel ---------- */
/* rend 0 si l'echeance, lue sur l'horloge h, est passee ; sinon met dans "reel" la meme en temps reel */
static int reporte(clockid_t h, const struct timespec *fin, struct timespec *reel)
{
    struct timespec ici;
    clock_gettime(h, &ici);
    long s = fin->tv_sec - ici.tv_sec, ns = fin->tv_nsec - ici.tv_nsec;
    if (ns < 0) ns += 1000000000, s--;
    int reste = s > 0 || (!s && ns > 0);
    clock_gettime(CLOCK_REALTIME, reel);
    if (reste) { reel->tv_sec += s; if ((reel->tv_nsec += ns) >= 1000000000) reel->tv_nsec -= 1000000000, reel->tv_sec++; }
    return reste;
}
static int horloge_connue(clockid_t h, const struct timespec *t) { return (h == CLOCK_REALTIME || h == CLOCK_MONOTONIC) && t->tv_nsec >= 0 && t->tv_nsec < 1000000000; }
#define ATTEND(essai) do { if (!horloge_connue(h, t)) return EINVAL; struct timespec r; int e, reste; \
    do { reste = reporte(h, t, &r); e = (essai); } while (e == ETIMEDOUT && reste && reporte(h, t, &r)); return e; } while (0)
int pthread_mutex_clocklock(pthread_mutex_t *m, clockid_t h, const struct timespec *t) { ATTEND(pthread_mutex_timedlock(m, &r)); }
int pthread_rwlock_clockrdlock(pthread_rwlock_t *l, clockid_t h, const struct timespec *t) { ATTEND(pthread_rwlock_timedrdlock(l, &r)); }
int pthread_rwlock_clockwrlock(pthread_rwlock_t *l, clockid_t h, const struct timespec *t) { ATTEND(pthread_rwlock_timedwrlock(l, &r)); }
int pthread_cond_clockwait(pthread_cond_t *c, pthread_mutex_t *m, clockid_t h, const struct timespec *t)
{
    if (!horloge_connue(h, t)) return EINVAL;
    struct timespec r;
    reporte(CLOCK_REALTIME, t, &r);
    reporte(h, t, &r);
    int horloge = c->horloge;
    c->horloge = CLOCK_REALTIME;
    int e = pthread_cond_timedwait(c, m, &r);
    c->horloge = horloge;
    return e == ETIMEDOUT && reporte(h, t, &r) ? 0 : e;       /* 0 : reveil sans signal, permis */
}
int sem_clockwait(sem_t *s, clockid_t h, const struct timespec *t)
{
    if (!horloge_connue(h, t)) { errno = EINVAL; return -1; }
    struct timespec r;
    int v, reste, avant = errno;
    do { reste = reporte(h, t, &r); v = sem_timedwait(s, &r); } while (v && errno == ETIMEDOUT && reste && reporte(h, t, &r));
    if (!v) errno = avant;
    return v;
}

/* ---------- char16_t, char32_t et formes a etat interne ---------- */
size_t mbrtoc32(char32_t *d, const char *s, size_t n, mbstate_t *e) { wchar_t w; size_t r = mbrtowc(&w, s ? s : "", s ? n : 1, e); if (s && d && r != (size_t)-2 && r != (size_t)-1) *d = w; return r; }
size_t mbrtoc16(char16_t *d, const char *s, size_t n, mbstate_t *e) { wchar_t w; size_t r = mbrtowc(&w, s ? s : "", s ? n : 1, e); if (s && d && r != (size_t)-2 && r != (size_t)-1) *d = w; return r; }
size_t c32rtomb(char *s, char32_t c, mbstate_t *e) { return wcrtomb(s, s ? (wchar_t)c : 0, e); }
size_t c16rtomb(char *s, char16_t c, mbstate_t *e) { return wcrtomb(s, s ? (wchar_t)c : 0, e); }
int mblen(const char *s, size_t n) { if (!s) return 0; return !n ? -1 : *s != 0; }
int mbtowc(wchar_t *w, const char *s, size_t n) { if (!s) return 0; if (!n) return -1; if (w) *w = (unsigned char)*s; return *s != 0; }
int wctomb(char *s, wchar_t w) { if (!s) return 0; return (int)wcrtomb(s, w, NULL); }
size_t mbstowcs(wchar_t *d, const char *s, size_t n) { return mbsrtowcs(d, &s, n, NULL); }
size_t wcstombs(char *d, const wchar_t *s, size_t n) { return wcsrtombs(d, &s, n, NULL); }

/* ---------- fin de programme et memoire ---------- */
void _Exit(int s) { _exit(s); }
pid_t _Fork(void) { return (pid_t)syscall(SYS_fork, 0, 0, 0); }
static void (*rapides[32])(void);
static int nrapides;
int at_quick_exit(void (*f)(void)) { if (nrapides >= 32) return -1; rapides[nrapides++] = f; return 0; }
void quick_exit(int s) { while (nrapides) rapides[--nrapides](); _exit(s); }
void *aligned_alloc(size_t al, size_t n)
{
    void *p = NULL;
    if (!al || (al & (al - 1))) { errno = EINVAL; return NULL; }
    int e = posix_memalign(&p, al < sizeof(void *) ? sizeof(void *) : al, n);
    if (e) errno = e;
    return p;
}
void *reallocarray(void *p, size_t n, size_t t) { if (t && n > (size_t)-1 / t) { errno = ENOMEM; return NULL; } size_t total = n * t; return realloc(p, total ? total : 1); }
char *secure_getenv(const char *n) { return getuid() == geteuid() && getgid() == getegid() ? getenv(n) : NULL; }
int putenv(char *s)
{
    char *eg = strchr(s, '=');
    if (!eg) return unsetenv(s);
    size_t l = eg - s + 1;
    for (char **e = environ; e && *e; e++) if (!strncmp(*e, s, l)) { *e = s; return 0; }
    /* la place est faite par setenv, puis la chaine de l'appelant prend celle de la copie */
    char *nom = strndup(s, l - 1);
    if (!nom) return -1;
    int r = setenv(nom, eg + 1, 1);
    for (char **e = environ; !r && e && *e; e++) if (!strncmp(*e, s, l)) { *e = s; break; }
    free(nom);
    return r;
}

/* ---------- nombres pseudo-aleatoires (aucun n'est propre au chiffrement) ---------- */
static unsigned long graine_r = 1, *etat_r = &graine_r;
long random(void) { *etat_r = *etat_r * 6364136223846793005UL + 1442695040888963407UL; return (long)(*etat_r >> 33); }
void srandom(unsigned g) { *etat_r = g; }
char *initstate(unsigned g, char *tampon, size_t n)
{
    if (n < 16) { errno = EINVAL; return NULL; }
    char *avant = (char *)etat_r;
    etat_r = (unsigned long *)(((unsigned long)tampon + 7) & ~7UL);
    *etat_r = g;
    return avant;
}
char *setstate(char *s) { char *avant = (char *)etat_r; etat_r = (unsigned long *)(((unsigned long)s + 7) & ~7UL); return avant; }
int rand_r(unsigned *g) { *g = *g * 1103515245u + 12345u; return (int)((*g >> 16) & RAND_MAX); }
/* la famille drand48 : congruence sur 48 bits, constantes fixees par la norme */
static unsigned short x48[3] = { 0x330e, 0xabcd, 0x1234 }, a48[3] = { 0xe66d, 0xdeec, 0x0005 }, c48 = 0xb;
static unsigned long joint(const unsigned short v[3]) { return v[0] | (unsigned long)v[1] << 16 | (unsigned long)v[2] << 32; }
static unsigned long pas48(unsigned short x[3])
{
    unsigned long r = (joint(x) * joint(a48) + c48) & 0xffffffffffffUL;
    x[0] = r; x[1] = r >> 16; x[2] = r >> 32;
    return r;
}
double erand48(unsigned short x[3]) { return (double)pas48(x) / 281474976710656.0; }
double drand48(void) { return erand48(x48); }
long nrand48(unsigned short x[3]) { return (long)(pas48(x) >> 17); }
long lrand48(void) { return nrand48(x48); }
long jrand48(unsigned short x[3]) { return (int)(pas48(x) >> 16); }
long mrand48(void) { return jrand48(x48); }
static void reglage48(void) { a48[0] = 0xe66d; a48[1] = 0xdeec; a48[2] = 5; c48 = 0xb; }
void srand48(long g) { x48[0] = 0x330e; x48[1] = g; x48[2] = g >> 16; reglage48(); }
unsigned short *seed48(unsigned short s[3]) { static unsigned short avant[3]; memcpy(avant, x48, sizeof x48); memcpy(x48, s, sizeof x48); reglage48(); return avant; }
void lcong48(unsigned short p[7]) { memcpy(x48, p, sizeof x48); memcpy(a48, p + 3, sizeof a48); c48 = p[6]; }

/* ---------- nombres et chaines ---------- */
static const char chiffres64[] = "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
long a64l(const char *s)
{
    unsigned v = 0;
    for (int i = 0; i < 6 && s[i]; i++) { const char *p = strchr(chiffres64, s[i]); if (!p) break; v |= (unsigned)(p - chiffres64) << (6 * i); }
    return (int)v;
}
char *l64a(long n)
{
    static char t[8];
    unsigned v = (unsigned)n;
    int i = 0;
    while (v) t[i++] = chiffres64[v & 63], v >>= 6;
    t[i] = 0;
    return t;
}
intmax_t imaxabs(intmax_t n) { return n < 0 ? -n : n; }
imaxdiv_t imaxdiv(intmax_t a, intmax_t b) { return (imaxdiv_t){ a / b, a % b }; }
intmax_t strtoimax(const char *s, char **f, int b) { return strtol(s, f, b); }
uintmax_t strtoumax(const char *s, char **f, int b) { return strtoul(s, f, b); }
/* qsort_r : tri par tas, en place */
static void echange(char *a, char *b, size_t t) { while (t--) { char c = *a; *a++ = *b; *b++ = c; } }
static void descend(char *v, size_t i, size_t n, size_t t, int (*cmp)(const void *, const void *, void *), void *arg)
{
    for (size_t f; (f = 2 * i + 1) < n; i = f) {
        if (f + 1 < n && cmp(v + f * t, v + (f + 1) * t, arg) < 0) f++;
        if (cmp(v + i * t, v + f * t, arg) >= 0) return;
        echange(v + i * t, v + f * t, t);
    }
}
void qsort_r(void *base, size_t n, size_t t, int (*cmp)(const void *, const void *, void *), void *arg)
{
    char *v = base;
    if (n < 2) return;
    for (size_t i = n / 2; i--; ) descend(v, i, n, t, cmp, arg);
    for (size_t k = n - 1; k; k--) { echange(v, v + k * t, t); descend(v, 0, k, t, cmp, arg); }
}
void *memmem(const void *m, size_t n, const void *s, size_t l)
{
    const char *p = m;
    if (!l) return (void *)p;
    for (size_t i = 0; l <= n && i <= n - l; i++) if (!memcmp(p + i, s, l)) return (void *)(p + i);
    return NULL;
}
int ffsl(long v) { return __builtin_ffsl(v); }
int ffsll(long long v) { return __builtin_ffsll(v); }
int strerror_r(int e, char *d, size_t n)
{
    const char *m = strerror(e);
    size_t l = strlen(m);
    if (n) { size_t k = l < n ? l : n - 1; memcpy(d, m, k); d[k] = 0; }
    return l < n ? 0 : ERANGE;
}
static const struct { int n; const char *nom; } signaux[] = {
#define S(x) { SIG##x, #x },
    S(HUP) S(INT) S(QUIT) S(ILL) S(TRAP) S(ABRT) S(BUS) S(FPE) S(KILL) S(USR1) S(SEGV) S(USR2) S(PIPE) S(ALRM) S(TERM) S(CHLD) S(CONT)
    S(STOP) S(TSTP) S(TTIN) S(TTOU) S(URG) S(XCPU) S(XFSZ) S(VTALRM) S(PROF) S(WINCH) S(POLL) S(SYS)
#undef S
};
int sig2str(int n, char *s)
{
    for (size_t i = 0; i < sizeof signaux / sizeof *signaux; i++) if (signaux[i].n == n) { strcpy(s, signaux[i].nom); return 0; }
    if (n < SIGRTMIN || n > SIGRTMAX) return -1;
    if (n == SIGRTMIN) strcpy(s, "RTMIN");
    else if (n == SIGRTMAX) strcpy(s, "RTMAX");
    else snprintf(s, SIG2STR_MAX, "RTMIN+%d", n - SIGRTMIN);
    return 0;
}
int str2sig(const char *s, int *n)
{
    char *f;
    long v;
    for (size_t i = 0; i < sizeof signaux / sizeof *signaux; i++) if (!strcmp(s, signaux[i].nom)) { *n = signaux[i].n; return 0; }
    if (!strcmp(s, "RTMIN")) { *n = SIGRTMIN; return 0; }
    if (!strcmp(s, "RTMAX")) { *n = SIGRTMAX; return 0; }
    if (!strncmp(s, "RTMIN+", 6) || !strncmp(s, "RTMAX-", 6)) {
        v = strtol(s + 6, &f, 10);
        if (*f || f == s + 6 || v <= 0 || v >= SIGRTMAX - SIGRTMIN) return -1;
        *n = s[4] == 'N' ? SIGRTMIN + v : SIGRTMAX - v;
        return 0;
    }
    v = strtol(s, &f, 10);
    if (!isdigit((unsigned char)*s) || *f || v < 1 || v > SIGRTMAX) return -1;
    *n = v;
    return 0;
}
void swab(const void *s, void *d, ssize_t n)
{
    const char *a = s;
    char *b = d;
    for (; n > 1; n -= 2, a += 2, b += 2) { char x = a[0]; b[0] = a[1]; b[1] = x; }
}

/* ---------- temps : le fuseau vient de TZ, sans heure d'ete ---------- */
int timespec_get(struct timespec *t, int base) { return base == TIME_UTC && !clock_gettime(CLOCK_REALTIME, t) ? base : 0; }
int getdate_err;
struct tm *getdate(const char *texte)
{
    static struct tm r;
    const char *modeles = getenv("DATEMSK");
    if (!modeles || !*modeles) { getdate_err = 1; return NULL; }
    FILE *f = fopen(modeles, "r");
    if (!f) { getdate_err = 2; return NULL; }
    char l[256];
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        time_t ici = time(NULL);
        struct tm base = *localtime(&ici), t = base;
        t.tm_year = t.tm_mon = t.tm_mday = t.tm_wday = -1000000;
        t.tm_hour = t.tm_min = t.tm_sec = 0;
        const char *fin = strptime(texte, l, &t);
        if (!fin || *fin) continue;
        fclose(f);
        /* les parties absentes viennent de la date du jour */
        int jour = t.tm_wday;
        if (t.tm_year == -1000000) t.tm_year = base.tm_year;
        if (t.tm_mon == -1000000) t.tm_mon = base.tm_mon;
        if (t.tm_mday == -1000000) t.tm_mday = jour >= 0 ? base.tm_mday + (jour - base.tm_wday + 7) % 7 : base.tm_mday;
        t.tm_isdst = 0;
        struct tm voulu = t;
        if (mktime(&t) == (time_t)-1 || (voulu.tm_mday >= 1 && voulu.tm_mday <= 31 && jour < 0 && t.tm_mday != voulu.tm_mday)) { getdate_err = 8; return NULL; }
        r = t;
        return &r;
    }
    fclose(f);
    getdate_err = 7;
    return NULL;
}
size_t confstr(int nom, char *d, size_t n)
{
    if (nom != _CS_PATH) { errno = EINVAL; return 0; }
    if (d && n) snprintf(d, n, "%s", "/bin");
    return sizeof "/bin";
}

/* ---------- flux et descripteurs ---------- */
int getc_unlocked(FILE *f) { return getc(f); }
int getchar_unlocked(void) { return getchar(); }
int putc_unlocked(int c, FILE *f) { return putc(c, f); }
int putchar_unlocked(int c) { return putchar(c); }
int fseeko(FILE *f, off_t o, int d) { return fseek(f, o, d); }
off_t ftello(FILE *f) { return ftell(f); }
int vdprintf(int fd, const char *m, va_list a)
{
    char *t;
    int n = vasprintf(&t, m, a);
    if (n < 0) return -1;
    for (int i = 0; i < n; ) { ssize_t k = write(fd, t + i, n - i); if (k <= 0) { free(t); return -1; } i += k; }
    free(t);
    return n;
}
int mkostemp(char *m, int drapeaux)
{
    if (drapeaux & ~(O_APPEND | O_CLOEXEC | O_SYNC | O_DSYNC)) { errno = EINVAL; return -1; }
    int f = mkstemp(m);
    if (f < 0) return f;
    if (drapeaux & O_CLOEXEC) fcntl(f, F_SETFD, FD_CLOEXEC);
    if (drapeaux & ~O_CLOEXEC) fcntl(f, F_SETFL, fcntl(f, F_GETFL) | (drapeaux & ~O_CLOEXEC));
    return f;
}
int lockf(int fd, int quoi, off_t taille)
{
    struct flock v = { .l_type = F_WRLCK, .l_whence = SEEK_CUR, .l_start = 0, .l_len = taille };
    if (quoi == F_LOCK) return fcntl(fd, F_SETLKW, &v);
    if (quoi == F_TLOCK) return fcntl(fd, F_SETLK, &v);
    if (quoi == F_ULOCK) { v.l_type = F_UNLCK; return fcntl(fd, F_SETLK, &v); }
    if (quoi != F_TEST) { errno = EINVAL; return -1; }
    if (fcntl(fd, F_GETLK, &v)) return -1;
    if (v.l_type == F_UNLCK || v.l_pid == getpid()) return 0;
    errno = EACCES;
    return -1;
}
int posix_close(int fd, int drapeaux) { (void)drapeaux; return close(fd); }
long gethostid(void) { char n[64] = ""; gethostname(n, sizeof n - 1); unsigned h = 2166136261u; for (char *p = n; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u; return (int)h; }
pid_t tcgetsid(int fd) { pid_t g = tcgetpgrp(fd); return g < 0 ? -1 : getsid(g); }
int ttyname_r(int fd, char *d, size_t n)
{
    int avant = errno;
    char *t = ttyname(fd);
    if (!t) { int e = errno; errno = avant; return e ? e : ENOTTY; }
    if (strlen(t) >= n) return ERANGE;
    strcpy(d, t);
    return 0;
}
int utimes(const char *p, const struct timeval t[2])
{
    struct timespec s[2];
    if (t) for (int i = 0; i < 2; i++) {
        if (t[i].tv_usec < 0 || t[i].tv_usec >= 1000000) { errno = EINVAL; return -1; }
        s[i] = (struct timespec){ t[i].tv_sec, t[i].tv_usec * 1000 };
    }
    return utimensat(AT_FDCWD, p, t ? s : NULL, 0);
}

/* ---------- dossiers ---------- */
long telldir(DIR *d) { return lseek(d->fd, 0, SEEK_CUR); }
void seekdir(DIR *d, long ou) { lseek(d->fd, ou, SEEK_SET); }
int readdir_r(DIR *d, struct dirent *e, struct dirent **r)
{
    int avant = errno;
    errno = 0;
    struct dirent *x = readdir(d);
    int err = errno;
    errno = avant;
    if (x) *e = *x;
    *r = x ? e : NULL;
    return x ? 0 : err;
}
/* une entree par appel, au format posix_dent */
ssize_t posix_getdents(int fd, void *d, size_t n, int drapeaux)
{
    if (drapeaux) { errno = EINVAL; return -1; }
    struct dirent e;
    off_t ou = lseek(fd, 0, SEEK_CUR);
    long r = syscall(SYS_getdents, fd, (long)&e, sizeof e);
    if (r != sizeof e) return r < 0 ? -1 : 0;
    size_t l = (offsetof(struct posix_dent, d_name) + strlen(e.d_name) + 8) & ~7UL;
    if (l > n) { lseek(fd, ou, SEEK_SET); errno = EINVAL; return -1; }
    struct posix_dent *p = d;
    struct stat st;
    p->d_ino = e.d_ino; p->d_reclen = l;
    p->d_type = fstatat(fd, e.d_name, &st, AT_SYMLINK_NOFOLLOW) ? DT_UNKNOWN : (st.st_mode & S_IFMT) >> 12;
    strcpy(p->d_name, e.d_name);
    return l;
}
