#include "libc.h"
char **environ;
extern void __retour_signal(void);

long __brut(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "memory");
    return r;
}
long syscall(long n, long a, long b, long c)
{
    long r = __brut(n, a, b, c);
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define S0(n) syscall(SYS_##n, 0, 0, 0)
#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))

#define BLOQUANT(type, appel) __entre_point(); type r_ = (appel); __sort_point(); return r_
ssize_t read(int f, void *b, size_t n) { BLOQUANT(ssize_t, S3(read, f, b, n)); }
ssize_t write(int f, const void *b, size_t n) { BLOQUANT(ssize_t, S3(write, f, b, n)); }
int open(const char *p, int fl, ...) { va_list a; va_start(a, fl); int m = (fl & O_CREAT) ? va_arg(a, int) : 0; va_end(a); __point_annulation(); return S3(open, p, fl, m); }
void (*__avant_close)(int);      /* aio : finir les demandes en cours avant de fermer */
int close(int f) { if (__avant_close) __avant_close(f); __point_annulation(); return S1(close, f); }
off_t lseek(int f, off_t o, int w) { return S3(lseek, f, o, w); }
int pipe(int *f) { return S1(pipe, f); }
int dup(int f) { return S1(dup, f); }
int dup2(int a, int b) { return S2(dup2, a, b); }
int fcntl(int f, int c, ...) { va_list a; va_start(a, c); int v = va_arg(a, int); va_end(a); return S3(fcntl, f, c, v); }
int ftruncate(int f, off_t n) { return S2(ftruncate, f, n); }
int stat(const char *p, struct stat *s) { return S2(stat, p, s); }
int fstat(int f, struct stat *s) { return S2(fstat, f, s); }
int access(const char *p, int m) { return S2(access, p, m); }
int chdir(const char *p) { return S1(chdir, p); }
char *getcwd(char *b, size_t n) { return S2(getcwd, b, n) < 0 ? NULL : b; }
int mkdir(const char *p, mode_t m) { return S2(mkdir, p, m); }
int rmdir(const char *p) { return S1(rmdir, p); }
int link(const char *a, const char *b) { return S2(link, a, b); }
int symlink(const char *a, const char *b) { return S2(symlink, a, b); }
ssize_t readlink(const char *p, char *b, size_t n) { return S3(readlink, p, b, n); }
int lstat(const char *p, struct stat *s) { return S2(lstat, p, s); }
int lchown(const char *p, uid_t u, gid_t g) { return S3(lchown, p, u, g); }
int unlink(const char *p) { return S1(unlink, p); }
int rename(const char *a, const char *b) { return S2(rename, a, b); }
int chmod(const char *p, mode_t m) { return S2(chmod, p, m); }
int fchmod(int f, mode_t m) { return S2(fchmod, f, m); }
int chown(const char *p, uid_t u, gid_t g) { return S3(chown, p, u, g); }
mode_t umask(mode_t m) { return S1(umask, m); }
int mknod(const char *p, mode_t m, u64 d) { return S3(mknod, p, m, d); }
int mkfifo(const char *p, mode_t m) { return mknod(p, S_IFIFO | m, 0); }
int utime(const char *p, const struct utimbuf *t) { return S2(utime, p, t); }
pid_t fork(void)
{
    __crochets_fork(0);
    pid_t p = S0(fork);
    if (!p) { __verrous_apres_fork(); __fils_apres_fork(); if (__aio_apres_fork) __aio_apres_fork(); }
    __crochets_fork(p ? 1 : 2);
    return p;
}
int execve(const char *p, char *const a[], char *const e[]) { return S3(execve, p, a, e); }
int execv(const char *p, char *const a[]) { return execve(p, a, environ); }
int execvp(const char *f, char *const a[])
{
    if (strchr(f, '/')) return execv(f, a);
    const char *p = getenv("PATH"); if (!p) p = "/bin";
    int acces = 0;
    while (*p) {
        char t[PATH_MAX]; int n = 0;
        while (*p && *p != ':') { if (n < PATH_MAX - 2) t[n++] = *p; p++; }
        if (*p) p++;
        if (!n) t[n++] = '.';
        snprintf(t + n, sizeof t - n, "/%s", f);
        execv(t, a);
        if (errno == EACCES) acces = 1;
    }
    errno = acces ? EACCES : ENOENT;
    return -1;
}
int execlp(const char *f, const char *a0, ...)
{
    const char *v[16]; int n = 1; va_list a; va_start(a, a0); v[0] = a0;
    while (n < 15 && (v[n] = va_arg(a, const char *))) n++;
    v[15] = NULL; va_end(a);
    return execvp(f, (char *const *)v);
}
void _exit(int c) { for (;;) __brut(SYS_exit, c, 0, 0); }
static void (*fins[16])(void); static int nfins;
int atexit(void (*f)(void)) { if (nfins == 16) return -1; fins[nfins++] = f; return 0; }
void exit(int c) { while (nfins) fins[--nfins](); _exit(c); }
pid_t waitpid(pid_t p, int *s, int o) { BLOQUANT(pid_t, S3(wait4, p, s, o)); }
pid_t wait(int *s) { return waitpid(-1, s, 0); }
pid_t getpid(void) { return S0(getpid); }
pid_t getppid(void) { return S0(getppid); }
pid_t getpgrp(void) { return S0(getpgrp); }
pid_t getpgid(pid_t p) { return S1(getpgid, p); }
pid_t getsid(pid_t p) { return S1(getsid, p); }
pid_t setsid(void) { return S0(setsid); }
int setpgid(pid_t p, pid_t g) { return S2(setpgid, p, g); }
uid_t getuid(void) { return S0(getuid); }
uid_t geteuid(void) { return S0(geteuid); }
gid_t getgid(void) { return S0(getgid); }
gid_t getegid(void) { return S0(getegid); }
int setuid(uid_t u) { return S1(setuid, u); }
int setgid(gid_t g) { return S1(setgid, g); }
int kill(pid_t p, int s) { return S2(kill, p, s); }
int raise(int s) { return kill(getpid(), s); }
unsigned alarm(unsigned s) { return S1(alarm, s); }
int pause(void) { BLOQUANT(int, S0(pause)); }
int nanosleep(const struct timespec *t, struct timespec *r) { BLOQUANT(int, S2(nanosleep, t, r)); }
unsigned sleep(unsigned s) { struct timespec t = { s, 0 }, r = { 0, 0 }; return nanosleep(&t, &r) ? r.tv_sec + (r.tv_nsec > 0) : 0; }
int usleep(unsigned u) { struct timespec t = { u / 1000000, (u % 1000000) * 1000L }; return nanosleep(&t, NULL); }

int sigaction(int s, const struct sigaction *a, struct sigaction *o)
{
    struct sigaction c;
    if (a) { c = *a; c.sa_restorer = __retour_signal; c.sa_flags |= SA_RESTORER; a = &c; }
    return S3(sigaction, s, a, o);
}
sighandler_t signal(int s, sighandler_t h)
{
    struct sigaction a = { h, SA_RESTART, 0, 0 }, o;
    return sigaction(s, &a, &o) ? SIG_ERR : o.sa_handler;
}
int sigprocmask(int h, const sigset_t *a, sigset_t *o)
{
    sigset_t m;
    if (a) m = *a & ~(1UL << 32), a = &m;       /* le signal 33 sert a pthread_cancel */
    return S3(sigprocmask, h, a, o);
}
int sigpending(sigset_t *s) { return S1(sigpending, s); }
int sigsuspend(const sigset_t *s) { BLOQUANT(int, S1(sigsuspend, s)); }
static int bon(int s) { if (s > 0 && s < NSIG) return 1; errno = EINVAL; return 0; }
int sigemptyset(sigset_t *s) { *s = 0; return 0; }
int sigfillset(sigset_t *s) { *s = ~0UL; return 0; }
int sigaddset(sigset_t *s, int n) { if (!bon(n)) return -1; *s |= 1UL << (n - 1); return 0; }
int sigdelset(sigset_t *s, int n) { if (!bon(n)) return -1; *s &= ~(1UL << (n - 1)); return 0; }
int sigismember(const sigset_t *s, int n) { return bon(n) ? (*s >> (n - 1)) & 1 : -1; }
int tcgetwinsize(int f, struct winsize *w) { return S3(ioctl, f, TIOCGWINSZ, w); }
int tcsetwinsize(int f, const struct winsize *w) { return S3(ioctl, f, TIOCSWINSZ, w); }
int tcgetattr(int f, struct termios *t) { return S3(ioctl, f, TCGETS, t); }
int tcsetattr(int f, int q, const struct termios *t) { (void)q; return S3(ioctl, f, TCSETS, t); }
pid_t tcgetpgrp(int f) { int g; return S3(ioctl, f, TIOCGPGRP, &g) < 0 ? -1 : g; }
int tcsetpgrp(int f, pid_t g) { int v = g; return S3(ioctl, f, TIOCSPGRP, &v); }
int isatty(int f) { struct termios t; return tcgetattr(f, &t) == 0; }
int uname(struct utsname *u) { return S1(uname, u); }
time_t time(time_t *t) { struct timeval v; S1(gettimeofday, &v); if (t) *t = v.tv_sec; return v.tv_sec; }
clock_t times(struct tms *t) { return S1(times, t); }
void *sbrk(long n)
{
    static long fin;
    if (!fin) fin = __brut(SYS_brk, 0, 0, 0);
    long ancien = fin;
    if (n && __brut(SYS_brk, fin + n, 0, 0) != fin + n) { errno = ENOMEM; return (void *)-1; }
    fin += n;
    return (void *)ancien;
}

DIR *opendir(const char *p)
{
    int f = open(p, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (f < 0) return NULL;
    DIR *d = malloc(sizeof *d);
    if (!d) { close(f); return NULL; }
    d->fd = f;
    return d;
}
struct dirent *readdir(DIR *d) { return S3(getdents, d->fd, &d->d, sizeof d->d) == sizeof d->d ? &d->d : NULL; }
int closedir(DIR *d) { int r = close(d->fd); free(d); return r; }
void rewinddir(DIR *d) { lseek(d->fd, 0, SEEK_SET); }

size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (u8)*a - (u8)*b; }
int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) if (*a != *b || !*a) return (u8)*a - (u8)*b; return 0; }
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) { } return r; }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return NULL; } }
char *strrchr(const char *s, int c) { const char *r = NULL; for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; } }
char *strstr(const char *s, const char *m) { size_t n = strlen(m); for (;; s++) { if (!strncmp(s, m, n)) return (char *)s; if (!*s) return NULL; } }
char *strdup(const char *s) { char *d = malloc(strlen(s) + 1); return d ? strcpy(d, s) : NULL; }
void *memcpy(void *d, const void *s, size_t n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) { char *a = d; const char *b = s; if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n]; return d; }
void *memset(void *d, int v, size_t n) { char *a = d; while (n--) *a++ = (char)v; return d; }
int memcmp(const void *x, const void *y, size_t n) { const u8 *a = x, *b = y; for (; n; n--, a++, b++) if (*a != *b) return *a - *b; return 0; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c | 32) >= 'a' && (c | 32) <= 'z'; }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isspace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

static u32 verrou_tas;
/* allocateur : liste de blocs, premier qui convient, fusion a la liberation */
struct bloc { size_t taille; int libre; struct bloc *suiv; long rembourrage; };
static struct bloc *tete, *queue;
static void *alloue(size_t n)
{
    if (n > 0x4000000) { errno = ENOMEM; return NULL; }
    n = (n + 15) & ~15UL;
    for (struct bloc *b = tete; b; b = b->suiv) if (b->libre && b->taille >= n) {
        if (b->taille >= n + sizeof *b + 16) {
            struct bloc *r = (struct bloc *)((char *)(b + 1) + n);
            r->taille = b->taille - n - sizeof *b; r->libre = 1; r->suiv = b->suiv;
            b->taille = n; b->suiv = r;
            if (queue == b) queue = r;
        }
        b->libre = 0;
        return b + 1;
    }
    struct bloc *b = sbrk(n + sizeof *b);
    if (b == (void *)-1) return NULL;
    b->taille = n; b->libre = 0; b->suiv = NULL;
    if (queue) queue->suiv = b; else tete = b;
    queue = b;
    return b + 1;
}
void *malloc(size_t n) { __verrou(&verrou_tas); void *p = alloue(n); __deverrou(&verrou_tas); return p; }
static void rend(void *p)
{
    ((struct bloc *)p - 1)->libre = 1;
    for (struct bloc *b = tete; b; b = b->suiv)
        while (b->libre && b->suiv && b->suiv->libre && (char *)(b + 1) + b->taille == (char *)b->suiv) {
            if (queue == b->suiv) queue = b;
            b->taille += sizeof *b + b->suiv->taille; b->suiv = b->suiv->suiv;
        }
}
void free(void *p) { if (!p) return; __verrou(&verrou_tas); rend(p); __deverrou(&verrou_tas); }
int posix_memalign(void **res, size_t al, size_t n)
{
    if (al < sizeof(void *) || (al & (al - 1))) return EINVAL;
    if (al > 0x100000 || n > 0x4000000) return ENOMEM;
    int avant = errno;
    __verrou(&verrou_tas);
    char *p = alloue(n + al + sizeof(struct bloc) + 32);
    if (!p) { __deverrou(&verrou_tas); errno = avant; return ENOMEM; }
    char *a = (char *)(((uintptr_t)p + sizeof(struct bloc) + 16 + al - 1) & ~(uintptr_t)(al - 1));
    struct bloc *v = (struct bloc *)p - 1, *h = (struct bloc *)a - 1;      /* le debut redevient libre */
    h->taille = (char *)(v + 1) + v->taille - a; h->libre = 0; h->suiv = v->suiv;
    v->taille = (char *)h - (char *)(v + 1); v->suiv = h;
    if (queue == v) queue = h;
    rend(p);
    __deverrou(&verrou_tas);
    *res = a;
    return 0;
}
void __verrous_apres_fork(void) { verrou_tas = 0; __flux_apres_fork(); }
void *calloc(size_t a, size_t b) { if (b && a > (size_t)-1 / b) return NULL; void *p = malloc(a * b); if (p) memset(p, 0, a * b); return p; }
void *realloc(void *p, size_t n)
{
    if (!p) return malloc(n);
    size_t v = ((struct bloc *)p - 1)->taille;
    if (v >= n) return p;
    void *q = malloc(n);
    if (q) { memcpy(q, p, v); free(p); }
    return q;
}
/* partie commune des strto* : rend la valeur absolue, "trop" si elle depasse 64 bits */
static unsigned long lit_entier(const char *s, char **fin, int base, int *neg, int *trop)
{
    const char *debut = s;
    unsigned long v = 0;
    int vu = 0;
    *neg = *trop = 0;
    if (fin) *fin = (char *)debut;
    if (base < 0 || base == 1 || base > 36) { errno = EINVAL; return 0; }
    while (isspace(*s)) s++;
    if (*s == '-' || *s == '+') *neg = *s++ == '-';
    if ((!base || base == 16) && *s == '0' && (s[1] | 32) == 'x' && isxdigit(s[2])) s += 2, base = 16;
    else if ((!base || base == 2) && *s == '0' && (s[1] | 32) == 'b' && (s[2] == '0' || s[2] == '1')) s += 2, base = 2;
    if (!base) base = *s == '0' ? 8 : 10;
    for (;; s++, vu = 1) {
        int c = isdigit(*s) ? *s - '0' : isalpha(*s) ? (*s | 32) - 'a' + 10 : 99;
        if (c >= base) break;
        if (__builtin_umull_overflow(v, base, &v) || __builtin_uaddl_overflow(v, c, &v)) *trop = 1;
    }
    if (fin && vu) *fin = (char *)s;
    return v;
}
long strtol(const char *s, char **fin, int base)
{
    int neg, trop;
    unsigned long v = lit_entier(s, fin, base, &neg, &trop);
    if (trop || v > (neg ? 1UL << 63 : ~0UL >> 1)) { errno = ERANGE; return neg ? (long)(1UL << 63) : (long)(~0UL >> 1); }
    return neg ? (long)(0 - v) : (long)v;
}
unsigned long strtoul(const char *s, char **fin, int base)
{
    int neg, trop;
    unsigned long v = lit_entier(s, fin, base, &neg, &trop);
    if (trop) { errno = ERANGE; return ~0UL; }
    return neg ? 0 - v : v;
}
int atoi(const char *s) { return (int)strtol(s, NULL, 10); }

static int env_index(const char *n)
{
    size_t l = strlen(n);
    for (int i = 0; environ[i]; i++) if (!strncmp(environ[i], n, l) && environ[i][l] == '=') return i;
    return -1;
}
char *getenv(const char *n) { int i = env_index(n); return i < 0 ? NULL : environ[i] + strlen(n) + 1; }
int setenv(const char *n, const char *v, int ecrase)
{
    int i = env_index(n), nb = 0;
    if (i >= 0 && !ecrase) return 0;
    char *s = malloc(strlen(n) + strlen(v) + 2);
    if (!s) return -1;
    strcpy(s, n); strcat(s, "="); strcat(s, v);
    if (i >= 0) { environ[i] = s; return 0; }
    while (environ[nb]) nb++;
    char **e = malloc((nb + 2) * sizeof *e);
    if (!e) return -1;
    memcpy(e, environ, nb * sizeof *e); e[nb] = s; e[nb + 1] = NULL; environ = e;
    return 0;
}
int unsetenv(const char *n)
{
    int i = env_index(n);
    if (i >= 0) do environ[i] = environ[i + 1]; while (environ[i++]);
    return 0;
}

size_t __formate_flottant(char *, size_t, size_t, long double, int, int, int, int, int, int, int, int, int);
int vsnprintf(char *d, size_t cap, const char *f, va_list a)
{
    size_t n = 0;
/* c est toujours evalue : il peut avancer un pointeur, meme quand la sortie est tronquee */
#define MET(c) do { char o_ = (c); if (n + 1 < cap) d[n] = o_; n++; } while (0)
    for (; *f; f++) {
        if (*f != '%') { MET(*f); continue; }
        int gauche = 0, zero = 0, plus = 0, blanc = 0, diese = 0, larg = 0, prec = -1, lng = 0;
        for (f++;; f++) {
            if (*f == '-') gauche = 1; else if (*f == '0') zero = 1; else if (*f == '+') plus = 1;
            else if (*f == ' ') blanc = 1; else if (*f == '#') diese = 1; else break;
        }
        if (*f == '*') { larg = va_arg(a, int); f++; if (larg < 0) gauche = 1, larg = -larg; }
        else while (isdigit(*f)) larg = larg * 10 + *f++ - '0';
        if (*f == '.') {
            prec = 0;
            if (*++f == '*') { prec = va_arg(a, int); f++; }
            else while (isdigit(*f)) prec = prec * 10 + *f++ - '0';
        }
        int courte = 0, longue = 0;
        for (;; f++) { if (*f == 'L') longue = 1; else if (*f == 'l' || *f == 'z' || *f == 'j' || *f == 't') lng = 1; else if (*f == 'h') courte++; else break; }
        char t[32], *s = t + sizeof t - 1, prefixe[3] = { 0 }; *s = 0;
        int l, zeros = 0;
        if (!*f) break;
        if (strchr("aAeEfFgG", *f)) {
            long double x = longue ? va_arg(a, long double) : va_arg(a, double);
            n = __formate_flottant(d, cap, n, x, *f, larg, prec, gauche, zero && !gauche, plus, blanc, diese, longue);
            continue;
        }
        if (*f == 's' && lng) {                 /* chaine large : un octet par caractere */
            const int *w = va_arg(a, const int *);
            if (!w) { static const int rien[] = { '(', 'n', 'u', 'l', 'l', ')', 0 }; w = rien; }
            for (l = 0; (prec < 0 || l < prec) && w[l]; l++) {}
            for (int i = l; !gauche && i < larg; i++) MET(' ');
            for (int i = 0; i < l; i++) MET(w[i]);
            for (int i = l; gauche && i < larg; i++) MET(' ');
            continue;
        }
        if (*f == 's') {
            s = va_arg(a, char *); if (!s) s = "(null)";
            for (l = 0; (prec < 0 || l < prec) && s[l]; l++) {}
        } else if (*f == 'c') { *--s = (char)va_arg(a, int); l = 1; }
        else if (*f == '%') { *--s = '%'; l = 1; }
        else if (*f == 'n') { *va_arg(a, int *) = (int)n; continue; }
        else {
            int signe = *f == 'd' || *f == 'i', base = *f == 'x' || *f == 'X' || *f == 'p' ? 16 : *f == 'o' ? 8 : 10;
            unsigned long v;
            if (*f == 'p') { v = (unsigned long)va_arg(a, void *); diese = 1; }
            else if (signe) {
                long x = lng ? va_arg(a, long) : va_arg(a, int);
                if (courte == 1) x = (short)x; else if (courte) x = (signed char)x;
                if (x < 0) prefixe[0] = '-'; else if (plus) prefixe[0] = '+'; else if (blanc) prefixe[0] = ' ';
                v = x < 0 ? -(unsigned long)x : (unsigned long)x;
            } else {
                v = lng ? va_arg(a, unsigned long) : va_arg(a, unsigned);
                if (courte == 1) v = (unsigned short)v; else if (courte) v = (unsigned char)v;
            }
            if (diese && base == 16 && v) prefixe[0] = '0', prefixe[1] = *f == 'X' ? 'X' : 'x';
            if (v || prec) do *--s = (*f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef")[v % base]; while (v /= base);
            if (diese && base == 8 && *s != '0') *--s = '0';
            l = (int)strlen(s);
            if (prec > l) zeros = prec - l;
            int p = (int)strlen(prefixe);
            if (zero && !gauche && prec < 0 && larg > l + p) zeros = larg - l - p;
        }
        int total = l + zeros + (int)strlen(prefixe);
        for (int i = total; !gauche && i < larg; i++) MET(' ');
        for (char *p = prefixe; *p; p++) MET(*p);
        for (int i = 0; i < zeros; i++) MET('0');
        for (int i = 0; i < l; i++) MET(s[i]);
        for (int i = total; gauche && i < larg; i++) MET(' ');
    }
    if (cap) d[n < cap ? n : cap - 1] = 0;
    return (int)n;
#undef MET
}
int snprintf(char *d, size_t n, const char *f, ...) { va_list a; va_start(a, f); int r = vsnprintf(d, n, f, a); va_end(a); return r; }
static int vdp(int fd, const char *f, va_list a)
{
    char t[1024], *p = t;
    va_list b; __builtin_va_copy(b, a);
    int n = vsnprintf(t, sizeof t, f, a);
    if (n > (int)sizeof t - 1) {
        if ((p = malloc((size_t)n + 1))) vsnprintf(p, (size_t)n + 1, f, b);
        else p = t, n = sizeof t - 1;
    }
    va_end(b);
    int r = write(fd, p, n) == n ? n : -1;
    if (p != t) free(p);
    return r;
}
int dprintf(int fd, const char *f, ...) { va_list a; va_start(a, f); int r = vdp(fd, f, a); va_end(a); return r; }
char *strerror(int e)
{
    static char *m[] = { "ok", "operation interdite", "fichier ou dossier inexistant", "processus inexistant", "appel interrompu",
        "erreur d'entree-sortie", "peripherique absent", "liste d'arguments trop longue", "format d'executable invalide",
        "descripteur invalide", "aucun processus fils", "ressource indisponible", "memoire insuffisante", "permission refusee",
        "adresse invalide" };
    if (e >= 0 && e < 15) return m[e];
    switch (e) {
    case EEXIST: return "existe deja"; case ENOTDIR: return "n'est pas un dossier"; case EISDIR: return "est un dossier";
    case ENOTSOCK: return "pas une prise"; case EADDRINUSE: return "adresse deja utilisee"; case EADDRNOTAVAIL: return "adresse indisponible";
    case ENETUNREACH: return "reseau inaccessible"; case ECONNRESET: return "connexion coupee par le correspondant"; case ECONNREFUSED: return "connexion refusee";
    case EISCONN: return "deja connectee"; case ENOTCONN: return "non connectee"; case EAFNOSUPPORT: return "famille d'adresses non geree";
    case EPROTOTYPE: return "type de prise inadapte"; case EPROTONOSUPPORT: return "protocole non gere"; case ENOPROTOOPT: return "option inconnue";
    case EDESTADDRREQ: return "destinataire manquant"; case EMSGSIZE: return "message trop long"; case EOPNOTSUPP: return "operation non geree";
    case EINVAL: return "argument invalide"; case ENOTEMPTY: return "dossier non vide"; case EPIPE: return "tube sans lecteur";
    case ENOSPC: return "plus de place"; case ENAMETOOLONG: return "nom trop long"; case ENOTTY: return "pas un terminal"; case ELOOP: return "trop de liens symboliques";
    }
    return "erreur";
}

/* motifs * ? [a-z] [!..] [[:classe:]] ; les options sont ignorees */
static int dans_classe(const char *n, size_t l, int c)
{
#define CL(nom, test) if (l == sizeof nom - 1 && !strncmp(n, nom, l)) return (test)
    CL("alpha", isalpha(c)); CL("digit", isdigit(c)); CL("alnum", isalnum(c)); CL("space", isspace(c));
    CL("upper", c >= 'A' && c <= 'Z'); CL("lower", c >= 'a' && c <= 'z'); CL("blank", c == ' ' || c == '\t');
    CL("punct", c > 32 && c < 127 && !isalnum(c)); CL("xdigit", isdigit(c) || ((c | 32) >= 'a' && (c | 32) <= 'f'));
    return 0;
}
/* apres le [ : la position suivant le ] si c appartient (ou non) a l'ensemble ; 0 sinon ; NULL : pas un ensemble */
static const char *ensemble(const char *p, int c, int *dedans)
{
    int non = *p == '!' || *p == '^', vu = 0, premier = 1;
    if (non) p++;
    for (; *p && (*p != ']' || premier); premier = 0) {
        const char *f;
        if (p[0] == '[' && p[1] == ':' && (f = strstr(p + 2, ":]"))) { vu |= dans_classe(p + 2, f - p - 2, c); p = f + 2; }
        else if (p[1] == '-' && p[2] && p[2] != ']') { vu |= c >= (u8)p[0] && c <= (u8)p[2]; p += 3; }
        else vu |= c == (u8)*p++;
    }
    if (*p != ']') return NULL;
    *dedans = vu != non;
    return p + 1;
}
static int correspond_motif(const char *m, const char *s, const char *debut, int opt)
{
    int tete = (opt & FNM_PERIOD) && *s == '.' && (s == debut || ((opt & FNM_PATHNAME) && s[-1] == '/'));
    int barre = (opt & FNM_PATHNAME) && *s == '/';
    if (!*m) return *s != 0;
    if (*m == '*') {
        if (tete) return 1;
        return !correspond_motif(m + 1, s, debut, opt) || (*s && !barre && !correspond_motif(m, s + 1, debut, opt)) ? 0 : 1;
    }
    if (!*s) return 1;
    if (*m == '[') {
        int dedans; const char *f = ensemble(m + 1, (u8)*s, &dedans);
        if (f) return dedans && !tete && !barre ? correspond_motif(f, s + 1, debut, opt) : 1;
    }
    if (*m == '?') return tete || barre ? 1 : correspond_motif(m + 1, s + 1, debut, opt);
    if (*m == '\\' && m[1] && !(opt & FNM_NOESCAPE)) m++;
    return *m == *s ? correspond_motif(m + 1, s + 1, debut, opt) : 1;
}
int fnmatch(const char *m, const char *s, int opt) { return correspond_motif(m, s, s, opt); }
