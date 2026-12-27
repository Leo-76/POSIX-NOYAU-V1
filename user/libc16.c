/* fonctions courantes : options, popen, chaines, conversions, asprintf */
#include <libc.h>
#include <posix.h>

char *optarg;
int optind = 1, opterr = 1, optopt;
int getopt(int ac, char *const av[], const char *opts)
{
    static int dans;                        /* position dans un groupe comme -abc */
    static int suivant;
    if (optind == 0) optind = 1, dans = 0;
    if (optind != suivant) dans = 0;        /* optind a ete reecrit : on repart */
    optarg = NULL;
    if (!dans) {
        const char *a = optind < ac ? av[optind] : NULL;
        if (!a || a[0] != '-' || !a[1]) return -1;
        if (a[1] == '-' && !a[2]) { optind++; return -1; }
        dans = 1;
    }
    int c = (unsigned char)av[optind][dans++];
    const char *p = c == ':' ? NULL : strchr(opts, c);
    int fini = !av[optind][dans], muet = opts[0] == ':' || (opts[0] == '+' && opts[1] == ':');
    if (p && p[1] == ':') {
        if (!fini) optarg = av[optind] + dans;
        else if (optind + 1 < ac) optarg = av[++optind];
        else {
            optind++; dans = 0; suivant = optind; optopt = c;
            if (!muet && opterr) dprintf(2, "%s: l'option -%c demande un argument\n", av[0], c);
            return muet ? ':' : '?';
        }
        fini = 1;
    }
    if (fini) optind++, dans = 0;
    suivant = optind;
    if (!p) {
        optopt = c;
        if (!muet && opterr) dprintf(2, "%s: option inconnue -%c\n", av[0], c);
        return '?';
    }
    return c;
}

/* ---------- popen ---------- */
static struct tuyau { FILE *f; pid_t p; struct tuyau *suivant; } *tuyaux;
FILE *popen(const char *commande, const char *mode)
{
    int lit = mode[0] == 'r', p[2], cloexec = strchr(mode, 'e') != NULL;
    if (mode[0] != 'r' && mode[0] != 'w') { errno = EINVAL; return NULL; }
    struct tuyau *t = malloc(sizeof *t);
    if (!t || pipe2(p, O_CLOEXEC)) { free(t); return NULL; }
    int mien = lit ? p[0] : p[1], sien = lit ? p[1] : p[0], cible = lit ? 1 : 0;
    pid_t fils = fork();
    if (!fils) {
        /* les flux ouverts par les popen precedents ne passent pas au nouveau fils */
        for (struct tuyau *u = tuyaux; u; u = u->suivant) close(fileno(u->f));
        if (sien == cible) fcntl(sien, F_SETFD, 0); else dup2(sien, cible);
        execl("/bin/sh", "sh", "-c", "--", commande, (char *)0);
        _exit(127);
    }
    close(sien);
    if (fils < 0 || !(t->f = fdopen(mien, lit ? "r" : "w"))) { close(mien); free(t); return NULL; }
    if (!cloexec) fcntl(mien, F_SETFD, 0);
    t->p = fils; t->suivant = tuyaux; tuyaux = t;
    return t->f;
}
int pclose(FILE *f)
{
    struct tuyau **u = &tuyaux, *t;
    while (*u && (*u)->f != f) u = &(*u)->suivant;
    if (!(t = *u)) { errno = EINVAL; return -1; }
    *u = t->suivant;
    fclose(f);
    int st;
    pid_t r;
    while ((r = waitpid(t->p, &st, 0)) < 0 && errno == EINTR) { }
    free(t);
    return r < 0 ? -1 : st;
}

/* ---------- descripteurs, fichiers, machine ---------- */
int pipe2(int f[2], int d) { return syscall(SYS_pipe2, (long)f, d, 0); }
int dup3(int a, int b, int d) { return syscall(SYS_dup3, a, b, d); }
int truncate(const char *c, off_t n) { return syscall(SYS_truncate, (long)c, n, 0); }
int gethostname(char *d, size_t n)
{
    struct utsname u;
    if (uname(&u)) return -1;
    if (n) { strncpy(d, u.nodename, n); d[n - 1] = 0; }
    return 0;
}
int getlogin_r(char *d, size_t n)
{
    const char *l = getlogin();
    if (!l) return ENXIO;
    if (strlen(l) >= n) return ERANGE;
    strcpy(d, l);
    return 0;
}

/* ---------- chaines et nombres ---------- */
char *strtok_r(char *s, const char *sep, char **reste)
{
    if (!s && !(s = *reste)) return NULL;
    s += strspn(s, sep);
    if (!*s) { *reste = NULL; return NULL; }
    char *f = s + strcspn(s, sep);
    if (*f) *f++ = 0; else f = NULL;
    *reste = f;
    return s;
}
size_t strlcpy(char *d, const char *s, size_t n)
{
    size_t l = strlen(s);
    if (n) { size_t k = l < n - 1 ? l : n - 1; memcpy(d, s, k); d[k] = 0; }
    return l;
}
size_t strlcat(char *d, const char *s, size_t n)
{
    size_t l = strnlen(d, n);
    return l == n ? n + strlen(s) : l + strlcpy(d + l, s, n - l);
}
long long strtoll(const char *s, char **f, int b) { return strtol(s, f, b); }           /* long et long long : 64 bits */
unsigned long long strtoull(const char *s, char **f, int b) { return strtoul(s, f, b); }
long long atoll(const char *s) { return strtol(s, NULL, 10); }
long long llabs(long long v) { return v < 0 ? -v : v; }
lldiv_t lldiv(long long a, long long b) { lldiv_t r = { a / b, a % b }; return r; }

int vasprintf(char **d, const char *f, va_list a)
{
    va_list b;
    va_copy(b, a);
    int n = vsnprintf(NULL, 0, f, b);
    va_end(b);
    if (n < 0 || !(*d = malloc((size_t)n + 1))) { *d = NULL; return -1; }
    return vsnprintf(*d, (size_t)n + 1, f, a);
}
int asprintf(char **d, const char *f, ...) { va_list a; va_start(a, f); int r = vasprintf(d, f, a); va_end(a); return r; }
