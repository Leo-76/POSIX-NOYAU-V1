/* appels *at, lignes, chaines, repertoires, signaux, locales */
#include <libc.h>
#include <pthread.h>
#include <wchar.h>
#include <langinfo.h>

/* ---------- appels *at ---------- */
static long appel5(long n, long a, long b, long c, long d, long e)
{
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e;
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define A(n, a, b, c, d, e) appel5(SYS_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e))
int openat(int d, const char *p, int drapeaux, ...)
{
    va_list a; va_start(a, drapeaux);
    int mode = drapeaux & O_CREAT ? va_arg(a, int) : 0;
    va_end(a);
    __point_annulation();
    return (int)A(openat, d, p, drapeaux, mode, 0);
}
int mkdirat(int d, const char *p, mode_t m) { return (int)A(mkdirat, d, p, m, 0, 0); }
int mknodat(int d, const char *p, mode_t m, unsigned r) { return (int)A(mknodat, d, p, m, r, 0); }
int mkfifoat(int d, const char *p, mode_t m) { return mknodat(d, p, (m & 07777) | S_IFIFO, 0); }
int fstatat(int d, const char *p, struct stat *s, int f) { return (int)A(fstatat, d, p, s, f, 0); }
int unlinkat(int d, const char *p, int f) { return (int)A(unlinkat, d, p, f, 0, 0); }
int renameat(int d1, const char *p, int d2, const char *q) { return (int)A(renameat, d1, p, d2, q, 0); }
int linkat(int d1, const char *p, int d2, const char *q, int f) { return (int)A(linkat, d1, p, d2, q, f); }
int symlinkat(const char *c, int d, const char *p) { return (int)A(symlinkat, c, d, p, 0, 0); }
ssize_t readlinkat(int d, const char *restrict p, char *restrict b, size_t n) { return A(readlinkat, d, p, b, n, 0); }
int fchownat(int d, const char *p, uid_t u, gid_t g, int f) { return (int)A(fchownat, d, p, u, g, f); }
int fchmodat(int d, const char *p, mode_t m, int f) { return (int)A(fchmodat, d, p, m, f, 0); }
int faccessat(int d, const char *p, int m, int f) { return (int)A(faccessat, d, p, m, f, 0); }
int utimensat(int d, const char *p, const struct timespec t[2], int f)
{
    if (!p) { errno = EINVAL; return -1; }
    return (int)A(utimensat, d, p, t, f, 0);
}
int futimens(int f, const struct timespec t[2]) { return (int)A(utimensat, f, 0, t, 0, 0); }
int fchdir(int f) { return (int)A(fchdir, f, 0, 0, 0, 0); }
int dirfd(DIR *d) { return d->fd; }
DIR *fdopendir(int f)
{
    struct stat s;
    if (fstat(f, &s)) return NULL;
    if (!S_ISDIR(s.st_mode)) { errno = ENOTDIR; return NULL; }
    DIR *d = malloc(sizeof *d);
    if (!d) return NULL;
    fcntl(f, F_SETFD, FD_CLOEXEC);
    d->fd = f;
    return d;
}
int alphasort(const struct dirent **a, const struct dirent **b) { return strcoll((*a)->d_name, (*b)->d_name); }
int scandir(const char *p, struct dirent ***liste, int (*choisit)(const struct dirent *), int (*compare)(const struct dirent **, const struct dirent **))
{
    DIR *d = opendir(p);
    if (!d) return -1;
    struct dirent **v = NULL; int n = 0, cap = 0, avant = errno;
    for (struct dirent *e; (errno = 0, e = readdir(d));) {
        if (choisit && !choisit(e)) continue;
        if (n == cap) {
            struct dirent **w = realloc(v, (cap = cap * 2 + 16) * sizeof *w);
            if (!w) goto rate;
            v = w;
        }
        if (!(v[n] = malloc(sizeof *e))) goto rate;
        memcpy(v[n++], e, sizeof *e);
    }
    closedir(d);
    if (compare && n) qsort(v, n, sizeof *v, (int (*)(const void *, const void *))compare);
    errno = avant;
    *liste = v;
    return n;
rate:
    while (n) free(v[--n]);
    free(v); closedir(d); errno = ENOMEM;
    return -1;
}

/* ---------- lignes et chaines ---------- */
ssize_t getdelim(char **restrict ligne, size_t *restrict n, int sep, FILE *restrict f)
{
    if (!ligne || !n) { errno = EINVAL; return -1; }
    size_t l = 0; int c;
    flockfile(f);
    while ((c = getc(f)) != EOF) {
        if (!*ligne || l + 2 > *n) {
            size_t cap = *n * 2 > l + 128 ? *n * 2 : l + 128;
            char *t = realloc(*ligne, cap);
            if (!t) { funlockfile(f); errno = ENOMEM; return -1; }
            *ligne = t; *n = cap;
        }
        (*ligne)[l++] = (char)c;
        if (c == (unsigned char)sep) break;
    }
    funlockfile(f);
    if (!l || ferror(f)) return -1;
    (*ligne)[l] = 0;
    return (ssize_t)l;
}
ssize_t getline(char **restrict ligne, size_t *restrict n, FILE *restrict f) { return getdelim(ligne, n, '\n', f); }
size_t strnlen(const char *s, size_t n) { size_t l = 0; while (l < n && s[l]) l++; return l; }
char *stpcpy(char *restrict d, const char *restrict s) { while ((*d = *s++)) d++; return d; }
char *stpncpy(char *restrict d, const char *restrict s, size_t n)
{
    size_t l = strnlen(s, n);
    memcpy(d, s, l); memset(d + l, 0, n - l);
    return d + l;
}
void *memccpy(void *restrict d, const void *restrict s, int c, size_t n)
{
    unsigned char *a = d; const unsigned char *b = s;
    while (n--) if ((*a++ = *b++) == (unsigned char)c) return a;
    return NULL;
}
int getsubopt(char **option, char *const *cles, char **valeur)
{
    char *s = *option, *fin = s + strcspn(s, ",");
    if (*fin) *fin++ = 0;
    *option = fin;
    char *egal = strchr(s, '=');
    size_t l = egal ? (size_t)(egal - s) : strlen(s);
    for (int i = 0; cles[i]; i++)
        if (strlen(cles[i]) == l && !memcmp(cles[i], s, l)) { *valeur = egal ? egal + 1 : NULL; return i; }
    *valeur = s;
    return -1;
}
char *mkdtemp(char *modele)
{
    static const char lettres[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    size_t n = strlen(modele);
    if (n < 6 || strcmp(modele + n - 6, "XXXXXX")) { errno = EINVAL; return NULL; }
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    unsigned long v = (unsigned long)t.tv_nsec ^ (unsigned long)getpid() << 16;
    for (int essai = 0; essai < 100; essai++) {
        unsigned long x = v += 2654435761u;
        for (int i = 6; i; i--, x /= 36) modele[n - i] = lettres[x % 36];
        if (!mkdir(modele, 0700)) return modele;
        if (errno != EEXIST) return NULL;
    }
    return NULL;
}

/* ---------- caracteres larges (locale C : un octet) ---------- */
size_t mbsnrtowcs(wchar_t *restrict d, const char **restrict s, size_t octets, size_t n, mbstate_t *restrict e)
{
    const unsigned char *p = (const unsigned char *)*s;
    size_t i = 0;
    for (; i < octets && (!d || i < n); i++) {
        if (d) d[i] = p[i];
        if (!p[i]) { if (d) *s = NULL; return i; }
    }
    if (d) *s += i;
    return i;
}
size_t wcsnrtombs(char *restrict d, const wchar_t **restrict s, size_t larges, size_t n, mbstate_t *restrict e)
{
    const wchar_t *p = *s;
    size_t i = 0;
    for (; i < larges && (!d || i < n); i++) {
        if ((unsigned)p[i] > 255) { if (d) *s = p + i; errno = EILSEQ; return (size_t)-1; }
        if (d) d[i] = (char)p[i];
        if (!p[i]) { if (d) *s = NULL; return i; }
    }
    if (d) *s += i;
    return i;
}
wchar_t *wcpcpy(wchar_t *restrict d, const wchar_t *restrict s) { while ((*d = *s++)) d++; return d; }
wchar_t *wcpncpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n)
{
    size_t l = wcsnlen(s, n);
    wmemcpy(d, s, l); wmemset(d + l, 0, n - l);
    return d + l;
}
int wcsncasecmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n; n--, a++, b++) {
        wint_t x = towlower(*a), y = towlower(*b);
        if (x != y) return x < y ? -1 : 1;
        if (!x) break;
    }
    return 0;
}
int wcscasecmp(const wchar_t *a, const wchar_t *b) { return wcsncasecmp(a, b, (size_t)-1); }

/* ---------- messages de signaux ---------- */
char *strsignal(int s)
{
    static const char *const noms[] = { 0, "deconnexion", "interruption", "abandon au clavier", "instruction illegale", "trace",
        "arret anormal", "erreur de bus", "erreur arithmetique", "tue", "signal utilisateur 1", "violation de memoire",
        "signal utilisateur 2", "tube brise", "reveil", "termine", 0, "fils termine", "reprise", "arrete", "arret au clavier",
        "lecture en arriere-plan", "ecriture en arriere-plan", "donnee urgente", "temps de calcul depasse", "fichier trop gros",
        "minuteur virtuel", "profilage", "taille de fenetre", "entree-sortie", "alimentation", "appel systeme incorrect" };
    static char autre[32];
    if (s > 0 && s < (int)(sizeof noms / sizeof *noms) && noms[s]) return (char *)noms[s];
    snprintf(autre, sizeof autre, "signal %d", s);
    return autre;
}
void psignal(int s, const char *texte)
{
    int e = errno;
    if (texte && *texte) fprintf(stderr, "%s: %s\n", texte, strsignal(s)); else fprintf(stderr, "%s\n", strsignal(s));
    fflush(stderr); errno = e;
}
void psiginfo(const siginfo_t *i, const char *texte) { psignal(i->si_signo, texte); }

/* ---------- locales : seules C et POSIX existent, un locale_t ne porte donc aucune donnee ---------- */
struct __locale { int masque; };
static struct __locale locale_globale;
static pthread_key_t cle_locale; static pthread_once_t cle_une = PTHREAD_ONCE_INIT;
static void cree_cle(void) { pthread_key_create(&cle_locale, NULL); }
locale_t newlocale(int masque, const char *nom, locale_t base)
{
    if (masque & ~LC_ALL_MASK || !nom) { errno = EINVAL; return (locale_t)0; }
    if (*nom && strcmp(nom, "C") && strcmp(nom, "POSIX")) { errno = ENOENT; return (locale_t)0; }
    if (base && base != LC_GLOBAL_LOCALE) return base;
    locale_t l = malloc(sizeof *l);
    if (!l) { errno = ENOMEM; return l; }
    l->masque = masque;
    return l;
}
locale_t duplocale(locale_t l)
{
    locale_t n = malloc(sizeof *n);
    if (!n) { errno = ENOMEM; return n; }
    *n = l == LC_GLOBAL_LOCALE ? locale_globale : *l;
    return n;
}
void freelocale(locale_t l) { free(l); }
locale_t uselocale(locale_t l)
{
    pthread_once(&cle_une, cree_cle);
    locale_t avant = pthread_getspecific(cle_locale);
    if (l) pthread_setspecific(cle_locale, l == LC_GLOBAL_LOCALE ? NULL : l);
    return avant ? avant : LC_GLOBAL_LOCALE;
}
#define SIMPLE(n) int n##_l(int c, locale_t l) { return n(c); }
SIMPLE(isalnum) SIMPLE(isalpha) SIMPLE(isblank) SIMPLE(iscntrl) SIMPLE(isdigit) SIMPLE(isgraph)
SIMPLE(islower) SIMPLE(isprint) SIMPLE(ispunct) SIMPLE(isspace) SIMPLE(isupper) SIMPLE(isxdigit) SIMPLE(tolower) SIMPLE(toupper)
#define LARGE(n) int n##_l(wint_t c, locale_t l) { return n(c); }
LARGE(iswalnum) LARGE(iswalpha) LARGE(iswblank) LARGE(iswcntrl) LARGE(iswdigit) LARGE(iswgraph)
LARGE(iswlower) LARGE(iswprint) LARGE(iswpunct) LARGE(iswspace) LARGE(iswupper) LARGE(iswxdigit)
wint_t towlower_l(wint_t c, locale_t l) { return towlower(c); }
wint_t towupper_l(wint_t c, locale_t l) { return towupper(c); }
wctype_t wctype_l(const char *n, locale_t l) { return wctype(n); }
int iswctype_l(wint_t c, wctype_t t, locale_t l) { return iswctype(c, t); }
wctrans_t wctrans_l(const char *n, locale_t l) { return wctrans(n); }
wint_t towctrans_l(wint_t c, wctrans_t t, locale_t l) { return towctrans(c, t); }
int strcoll_l(const char *a, const char *b, locale_t l) { return strcoll(a, b); }
size_t strxfrm_l(char *restrict d, const char *restrict s, size_t n, locale_t l) { return strxfrm(d, s, n); }
int strcasecmp_l(const char *a, const char *b, locale_t l) { return strcasecmp(a, b); }
int strncasecmp_l(const char *a, const char *b, size_t n, locale_t l) { return strncasecmp(a, b, n); }
int wcscoll_l(const wchar_t *a, const wchar_t *b, locale_t l) { return wcscoll(a, b); }
size_t wcsxfrm_l(wchar_t *restrict d, const wchar_t *restrict s, size_t n, locale_t l) { return wcsxfrm(d, s, n); }
int wcscasecmp_l(const wchar_t *a, const wchar_t *b, locale_t l) { return wcscasecmp(a, b); }
int wcsncasecmp_l(const wchar_t *a, const wchar_t *b, size_t n, locale_t l) { return wcsncasecmp(a, b, n); }
char *strerror_l(int e, locale_t l) { return strerror(e); }
size_t strftime_l(char *restrict d, size_t n, const char *restrict f, const struct tm *restrict t, locale_t l) { return strftime(d, n, f, t); }
char *nl_langinfo_l(nl_item i, locale_t l) { return nl_langinfo(i); }
