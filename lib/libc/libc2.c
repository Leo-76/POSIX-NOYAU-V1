/* Flux, chaines, utilitaires, temps, comptes, configuration */
#include <libc.h>
#include <pthread.h>

/* ---------- flux ---------- */
struct FILE { int fd, mode, tampon, erreur, fin, retour, ouvert, ecriture; char *b; size_t taille, n, pos; char interne[BUFSIZ];
    struct memoire *m; };
/* flux en memoire (fd = -1) : fmemopen travaille dans un tampon fixe, open_memstream dans un tampon qui grandit */
struct memoire { char *d; size_t cap, len, pos; char **rend; size_t *rend_taille; int grandit, ajout, a_liberer; };
#define LIT 1
#define ECRIT 2
static struct FILE flux[FOPEN_MAX] = {
    { .fd = 0, .mode = LIT, .tampon = -1, .retour = EOF, .ouvert = 1 },
    { .fd = 1, .mode = ECRIT, .tampon = -1, .retour = EOF, .ouvert = 1 },
    { .fd = 2, .mode = ECRIT, .tampon = _IONBF, .retour = EOF, .ouvert = 1 },
};
FILE *stdin = &flux[0], *stdout = &flux[1], *stderr = &flux[2];

static u32 verrou_flux; static unsigned long proprio; static int profondeur;
static void prend_flux(void)
{
    unsigned long moi = pthread_self();
    if (proprio != moi) __verrou(&verrou_flux), proprio = moi;
    profondeur++;
}
static void lache_flux(void) { if (!--profondeur) proprio = 0, __deverrou(&verrou_flux); }
void flockfile(FILE *f) { prend_flux(); }
void funlockfile(FILE *f) { lache_flux(); }
int ftrylockfile(FILE *f)
{
    if (proprio != pthread_self() && verrou_flux) return 1;
    prend_flux();
    return 0;
}
void __flux_apres_fork(void) { verrou_flux = 0; proprio = 0; profondeur = 0; }
static ssize_t es_lit(FILE *f, void *d, size_t n)
{
    struct memoire *m = f->m;
    if (!m) return read(f->fd, d, n);
    size_t k = m->pos < m->len ? m->len - m->pos : 0;
    if (k > n) k = n;
    memcpy(d, m->d + m->pos, k); m->pos += k;
    return (ssize_t)k;
}
static void mem_rend(struct memoire *m)
{
    if (m->rend) *m->rend = m->d, *m->rend_taille = m->pos < m->len ? m->pos : m->len;
}
static ssize_t es_ecrit(FILE *f, const void *s, size_t n)
{
    struct memoire *m = f->m;
    if (!m) return write(f->fd, s, n);
    if (m->ajout) m->pos = m->len;
    if (m->grandit) {
        if (m->pos + n + 1 > m->cap) {
            size_t cap = (m->pos + n + 1) * 2;
            char *d = realloc(m->d, cap);
            if (!d) { errno = ENOMEM; return -1; }
            memset(d + m->cap, 0, cap - m->cap);
            m->d = d; m->cap = cap;
        }
    } else {
        if (n > m->cap - m->pos) n = m->cap - m->pos;
        if (!n) { errno = ENOSPC; return -1; }
    }
    memcpy(m->d + m->pos, s, n); m->pos += n;
    if (m->pos > m->len) { m->len = m->pos; if (m->len < m->cap) m->d[m->len] = 0; }
    mem_rend(m);
    return (ssize_t)n;
}
static off_t es_deplace(FILE *f, off_t o, int w)
{
    struct memoire *m = f->m;
    if (!m) return lseek(f->fd, o, w);
    if (w != SEEK_SET && w != SEEK_CUR && w != SEEK_END) { errno = EINVAL; return -1; }
    off_t p = o + (off_t)(w == SEEK_CUR ? m->pos : w == SEEK_END ? m->len : 0);
    if (p < 0 || (!m->grandit && (size_t)p > m->cap)) { errno = EINVAL; return -1; }
    m->pos = p;
    mem_rend(m);
    return p;
}
static int es_ferme(FILE *f)
{
    struct memoire *m = f->m;
    if (!m) return close(f->fd);
    mem_rend(m);
    if (m->a_liberer) free(m->d);       /* le tampon d'open_memstream appartient a l'appelant */
    free(m); f->m = NULL;
    return 0;
}
static void prepare(FILE *f)
{
    if (!f->b) f->b = f->interne, f->taille = BUFSIZ;
    if (f->tampon < 0) { int e = errno; f->tampon = isatty(f->fd) ? _IOLBF : _IOFBF; errno = e; }
}
static int vide(FILE *f)
{
    size_t fait = 0;
    while (f->ecriture && fait < f->n) {
        ssize_t r = es_ecrit(f, f->b + fait, f->n - fait);
        if (r <= 0) { f->erreur = 1; f->n = 0; return EOF; }
        fait += r;
    }
    if (f->ecriture) f->n = 0;
    return 0;
}
/* rend au noyau ce qui a ete lu d'avance */
static void abandonne_lecture(FILE *f)
{
    if (!f->ecriture && f->n > f->pos) { int e = errno; es_deplace(f, -(long)(f->n - f->pos), SEEK_CUR); errno = e; }
    if (!f->ecriture) f->n = f->pos = 0;
    f->retour = EOF;
}
static void vide_tout(void) { fflush(NULL); }
static void inscrit(void) { static int fait; if (!fait) fait = 1, atexit(vide_tout); }
int fflush(FILE *f)
{
    prend_flux();
    int r = 0;
    if (f) r = vide(f);
    else for (int i = 0; i < FOPEN_MAX; i++) if (flux[i].ouvert) r |= vide(&flux[i]);
    lache_flux();
    return r;
}
static size_t ecrit_flux(const void *s, size_t t, size_t nb, FILE *f);
size_t fwrite(const void *s, size_t t, size_t nb, FILE *f) { prend_flux(); size_t r = ecrit_flux(s, t, nb, f); lache_flux(); return r; }
static size_t ecrit_flux(const void *s, size_t t, size_t nb, FILE *f)
{
    size_t total = t * nb, i = 0;
    if (!total || !(f->mode & ECRIT)) { if (total) f->erreur = 1, errno = EBADF; return 0; }
    prepare(f); inscrit();
    if (!f->ecriture) abandonne_lecture(f), f->ecriture = 1;
    int saut = 0;
    for (; i < total; i++) {
        if (f->n == f->taille && vide(f)) return i / t;
        saut |= (f->b[f->n++] = ((const char *)s)[i]) == '\n';
    }
    if ((f->tampon == _IONBF || (f->tampon == _IOLBF && saut)) && vide(f)) return 0;
    return nb;
}
static int octet(FILE *f)
{
    if (f->retour != EOF) { int c = f->retour; f->retour = EOF; return c; }
    if (!(f->mode & LIT)) { f->erreur = 1; return EOF; }
    prepare(f);
    if (f->ecriture) { vide(f); f->ecriture = 0; f->n = f->pos = 0; }
    if (f->pos == f->n) {
        if (f == stdin && stdout->tampon == _IOLBF) vide(stdout);
        ssize_t r = es_lit(f, f->b, f->tampon == _IONBF ? 1 : f->taille);
        if (r <= 0) { if (r) f->erreur = 1; else f->fin = 1; return EOF; }
        f->n = r; f->pos = 0;
    }
    return (u8)f->b[f->pos++];
}
size_t fread(void *d, size_t t, size_t nb, FILE *f)
{
    size_t i = 0;
    for (int c; i < t * nb && (c = octet(f)) != EOF; i++) ((char *)d)[i] = (char)c;
    return t ? i / t : 0;
}
int fgetc(FILE *f) { return octet(f); }
int getc(FILE *f) { return octet(f); }
int getchar(void) { return octet(stdin); }
int ungetc(int c, FILE *f) { if (c == EOF || f->retour != EOF) return EOF; f->retour = (u8)c; f->fin = 0; return (u8)c; }
int fputc(int c, FILE *f) { char x = (char)c; return fwrite(&x, 1, 1, f) == 1 ? (u8)x : EOF; }
int putc(int c, FILE *f) { return fputc(c, f); }
int putchar(int c) { return fputc(c, stdout); }
int fputs(const char *s, FILE *f) { size_t n = strlen(s); return !n || fwrite(s, 1, n, f) == n ? 0 : EOF; }
int puts(const char *s) { return fputs(s, stdout) || fputc('\n', stdout) == EOF ? EOF : 0; }
char *fgets(char *d, int n, FILE *f)
{
    int i = 0, c = 0;
    while (i < n - 1 && (c = octet(f)) != EOF) { d[i++] = (char)c; if (c == '\n') break; }
    if (!i && c == EOF) return NULL;
    d[i] = 0;
    return d;
}
static int lit_mode(const char *m, int *drapeaux)
{
    int plus = !!strchr(m, '+');
    if (*m == 'r') *drapeaux = plus ? O_RDWR : O_RDONLY;
    else if (*m == 'w') *drapeaux = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_TRUNC;
    else if (*m == 'a') *drapeaux = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_APPEND;
    else { errno = EINVAL; return 0; }
    return plus ? LIT | ECRIT : *m == 'r' ? LIT : ECRIT;
}
static FILE *installe(int fd, int mode)
{
    for (int i = 0; i < FOPEN_MAX; i++) if (!flux[i].ouvert) {
        FILE *f = &flux[i];
        memset(f, 0, sizeof *f);
        f->fd = fd; f->mode = mode; f->tampon = -1; f->retour = EOF; f->ouvert = 1;
        inscrit();
        return f;
    }
    errno = EMFILE;
    return NULL;
}
FILE *fdopen(int fd, const char *m) { int d, mode = lit_mode(m, &d); return mode ? installe(fd, mode) : NULL; }
FILE *fopen(const char *p, const char *m)
{
    int d, mode = lit_mode(m, &d);
    if (!mode) return NULL;
    int fd = open(p, d, 0666);
    if (fd < 0) return NULL;
    FILE *f = installe(fd, mode);
    if (!f) close(fd);
    return f;
}
int fclose(FILE *f)
{
    int r = vide(f);
    if (es_ferme(f)) r = EOF;
    f->ouvert = 0;
    return r;
}
FILE *freopen(const char *p, const char *m, FILE *f)
{
    int d, mode = lit_mode(m, &d);
    fclose(f);
    if (!mode) return NULL;
    int fd = open(p, d, 0666);
    if (fd < 0) return NULL;
    memset(f, 0, sizeof *f);
    f->fd = fd; f->mode = mode; f->tampon = -1; f->retour = EOF; f->ouvert = 1;
    return f;
}
static FILE *flux_memoire(struct memoire *m, int mode)
{
    FILE *f = installe(-1, mode);
    if (!f) { if (m->a_liberer) free(m->d); free(m); return NULL; }
    f->m = m; f->tampon = _IOFBF;
    return f;
}
FILE *fmemopen(void *restrict tampon, size_t n, const char *restrict mode)
{
    int d, md = lit_mode(mode, &d);
    if (!md) return NULL;
    struct memoire *m = calloc(1, sizeof *m);
    if (!m) return NULL;
    m->cap = n; m->d = tampon;
    if (!tampon) { if (!(m->d = calloc(1, n + 1))) { free(m); errno = ENOMEM; return NULL; } m->a_liberer = 1; }
    if (*mode == 'r') m->len = n;
    else if (*mode == 'w') { if (n) m->d[0] = 0; }
    else { m->ajout = 1; m->len = m->pos = strnlen(m->d, n); }
    return flux_memoire(m, md);
}
FILE *open_memstream(char **rend, size_t *taille)
{
    if (!rend || !taille) { errno = EINVAL; return NULL; }
    struct memoire *m = calloc(1, sizeof *m);
    if (!m || !(m->d = calloc(1, 64))) { free(m); errno = ENOMEM; return NULL; }
    m->cap = 64; m->grandit = 1; m->rend = rend; m->rend_taille = taille;
    FILE *f = flux_memoire(m, ECRIT);
    if (f) mem_rend(m); else free(m->d);
    return f;
}
int fileno(FILE *f) { if (f->m) errno = EBADF; return f->fd; }
int feof(FILE *f) { return f->fin; }
int ferror(FILE *f) { return f->erreur; }
void clearerr(FILE *f) { f->fin = f->erreur = 0; }
int setvbuf(FILE *f, char *b, int mode, size_t n)
{
    if (mode < _IOFBF || mode > _IONBF) return -1;
    vide(f); f->tampon = mode;
    if (b && n) f->b = b, f->taille = n;
    return 0;
}
void setbuf(FILE *f, char *b) { setvbuf(f, b, b ? _IOFBF : _IONBF, BUFSIZ); }
int fseek(FILE *f, long o, int w)
{
    if (vide(f)) return -1;
    if (!f->ecriture && w == SEEK_CUR && f->retour != EOF) o--;
    abandonne_lecture(f);
    f->ecriture = 0; f->n = f->pos = 0; f->fin = 0;
    return es_deplace(f, o, w) < 0 ? -1 : 0;
}
long ftell(FILE *f)
{
    long p = es_deplace(f, 0, SEEK_CUR);
    if (p < 0) return -1;
    return f->ecriture ? p + (long)f->n : p - (long)(f->n - f->pos) - (f->retour != EOF);
}
void rewind(FILE *f) { fseek(f, 0, SEEK_SET); clearerr(f); }
int fgetpos(FILE *f, fpos_t *p) { return (*p = ftell(f)) < 0 ? -1 : 0; }
int fsetpos(FILE *f, const fpos_t *p) { return fseek(f, *p, SEEK_SET); }
int vfprintf(FILE *f, const char *m, va_list a)
{
    char t[1024], *p = t;
    va_list b; __builtin_va_copy(b, a);
    int n = vsnprintf(t, sizeof t, m, a);
    if (n > (int)sizeof t - 1) {
        if ((p = malloc((size_t)n + 1))) vsnprintf(p, (size_t)n + 1, m, b);
        else p = t, n = sizeof t - 1;
    }
    va_end(b);
    int r = !n || fwrite(p, 1, n, f) == (size_t)n ? n : -1;
    if (p != t) free(p);
    return r;
}
int vprintf(const char *m, va_list a) { return vfprintf(stdout, m, a); }
int printf(const char *m, ...) { va_list a; va_start(a, m); int r = vfprintf(stdout, m, a); va_end(a); return r; }
int fprintf(FILE *f, const char *m, ...) { va_list a; va_start(a, m); int r = vfprintf(f, m, a); va_end(a); return r; }
int vsprintf(char *d, const char *m, va_list a) { return vsnprintf(d, 0x7fffffff, m, a); }
int sprintf(char *d, const char *m, ...) { va_list a; va_start(a, m); int r = vsprintf(d, m, a); va_end(a); return r; }
void perror(const char *s) { fprintf(stderr, "%s: %s\n", s, strerror(errno)); }
int remove(const char *p) { struct stat s; if (stat(p, &s)) return -1; return S_ISDIR(s.st_mode) ? rmdir(p) : unlink(p); }
char *tmpnam(char *d)
{
    static char interne[L_tmpnam]; static int n;
    if (!d) d = interne;
    do snprintf(d, L_tmpnam, "/tmp/t%d.%d", (int)getpid(), n++); while (!access(d, F_OK));
    return d;
}
FILE *tmpfile(void)
{
    char n[L_tmpnam];
    FILE *f = fopen(tmpnam(n), "w+");
    if (f) unlink(n);
    return f;
}

/* ---------- scanf ---------- */
struct source { FILE *f; const char *s; int lus; };
static int pris(struct source *x) { int c = x->f ? octet(x->f) : *x->s ? (u8)*x->s++ : EOF; if (c != EOF) x->lus++; return c; }
static void rendu(struct source *x, int c) { if (c == EOF) return; x->lus--; if (x->f) ungetc(c, x->f); else x->s--; }
static int balaye(struct source *x, const char *m, va_list a)
{
    int faits = 0, c;
    for (; *m; m++) {
        if (isspace(*m)) { while (isspace(c = pris(x))) { } rendu(x, c); continue; }
        if (*m != '%' || m[1] == '%') {
            if (*m == '%') { m++; while (isspace(c = pris(x))) { } rendu(x, c); }
            if ((c = pris(x)) != (u8)*m) { rendu(x, c); return c == EOF && !faits ? EOF : faits; }
            continue;
        }
        int tait = 0, larg = 0, taille = 0;
        if (*++m == '*') tait = 1, m++;
        while (isdigit(*m)) larg = larg * 10 + *m++ - '0';
        if (*m == 'h') taille = -1, m++; else if (*m == 'l') taille = 1, m++;
        else if (*m == 'L') taille = 2, m++;
        if (*m == 'n') { if (!tait) *va_arg(a, int *) = x->lus; continue; }
        if (*m != 'c' && *m != '[') { while (isspace(c = pris(x))) { } rendu(x, c); }
        if (*m == 's' || *m == 'c' || *m == '[') {
            char ens[256]; int non = 0;
            if (*m == '[') {
                int k = 0;
                if (*++m == '^') non = 1, m++;
                if (*m == ']') ens[k++] = *m++;
                while (*m && *m != ']') {
                    if (m[1] == '-' && m[2] && m[2] != ']') { for (int y = (u8)*m; y <= (u8)m[2] && k < 255; y++) ens[k++] = (char)y; m += 3; }
                    else if (k < 255) ens[k++] = *m++; else m++;
                }
                ens[k] = 0;
            }
            int type = *m == ']' ? '[' : *m, max = larg ? larg : type == 'c' ? 1 : 0x7fffffff, n = 0;
            char *d = tait ? NULL : va_arg(a, char *);
            while (n < max && (c = pris(x)) != EOF) {
                if ((type == 's' && isspace(c)) || (type == '[' && (!!strchr(ens, c) == non))) { rendu(x, c); break; }
                if (d) { if (taille == 1) ((int *)d)[n] = (u8)c; else d[n] = (char)c; }
                n++;
            }
            if (!n) return c == EOF && !faits ? EOF : faits;
            if (d && type != 'c') { if (taille == 1) ((int *)d)[n] = 0; else d[n] = 0; }
        } else if (strchr("aAeEfFgG", *m)) {
            /* le plus long texte qui peut commencer un nombre, puis strtod doit le prendre en entier */
            char t[512]; int n = 0, hexa = 0, exp = 0, point = 0;
            if (!larg || larg > (int)sizeof t - 1) larg = sizeof t - 1;
            c = pris(x);
            #define PRENDS() (t[n++] = (char)c, c = pris(x))
            if ((c == '+' || c == '-') && n < larg) PRENDS();
            if ((c | 32) == 'i' || (c | 32) == 'n') {
                const char *mot = (c | 32) == 'i' ? "infinity" : "nan";
                while (*mot && n < larg && (c | 32) == *mot) mot++, PRENDS();
            } else {
                if (c == '0' && n < larg) { PRENDS(); if ((c | 32) == 'x' && n < larg) hexa = 1, PRENDS(); }
                while (n < larg) {
                    if (hexa ? isxdigit(c) : isdigit(c)) { }
                    else if (c == '.' && !point && !exp) point = 1;
                    else if ((c | 32) == (hexa ? 'p' : 'e') && !exp && n) {
                        exp = 1; hexa = 0; PRENDS();
                        if ((c == '+' || c == '-') && n < larg) PRENDS();
                        continue;
                    } else break;
                    PRENDS();
                }
            }
            #undef PRENDS
            rendu(x, c);
            if (!n) return c == EOF && !faits ? EOF : faits;
            t[n] = 0;
            char *fin;
            int e = errno;
            if (taille == 2) { long double v = strtold(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, long double *) = v; }
            else if (taille == 1) { double v = strtod(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, double *) = v; }
            else { float v = strtof(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, float *) = v; }
            errno = e;
        } else {
            int base = *m == 'x' || *m == 'X' ? 16 : *m == 'o' ? 8 : *m == 'i' ? 0 : 10, neg = 0, n = 0;
            if (!larg) larg = 63;
            unsigned long v = 0;
            c = pris(x);
            if ((c == '-' || c == '+') && larg) neg = c == '-', c = pris(x), larg--;
            if (c == '0' && (base == 0 || base == 16)) {
                n++; larg--; c = pris(x);
                if (c == 'x' || c == 'X') base = 16, c = pris(x), larg--;
                else if (!base) base = 8;
            }
            if (!base) base = 10;
            for (; larg > 0; larg--, c = pris(x), n++) {
                int k = isdigit(c) ? c - '0' : isalpha(c) ? (c | 32) - 'a' + 10 : 99;
                if (k >= base) break;
                v = v * base + k;
            }
            rendu(x, c);
            if (!n) return c == EOF && !faits ? EOF : faits;
            if (neg) v = -v;
            if (!tait) {
                if (taille > 0) *va_arg(a, long *) = (long)v;
                else if (taille < 0) *va_arg(a, short *) = (short)v;
                else *va_arg(a, int *) = (int)v;
            }
        }
        if (!tait) faits++;
    }
    return faits;
}
int vfscanf(FILE *f, const char *m, va_list a) { struct source x = { f, 0, 0 }; va_list c; __builtin_va_copy(c, a); int r = balaye(&x, m, c); __builtin_va_end(c); return r; }
int vscanf(const char *m, va_list a) { return vfscanf(stdin, m, a); }
int scanf(const char *m, ...) { va_list a; va_start(a, m); struct source x = { stdin, 0, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }
int fscanf(FILE *f, const char *m, ...) { va_list a; va_start(a, m); struct source x = { f, 0, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }
int vsscanf(const char *s, const char *m, va_list a) { struct source x = { 0, s, 0 }; va_list c; __builtin_va_copy(c, a); int r = balaye(&x, m, c); __builtin_va_end(c); return r; }
int sscanf(const char *s, const char *m, ...) { va_list a; va_start(a, m); struct source x = { 0, s, 0 }; int r = balaye(&x, m, a); va_end(a); return r; }

/* ---------- chaines et utilitaires ---------- */
size_t strspn(const char *s, const char *e) { size_t n = 0; while (s[n] && strchr(e, s[n])) n++; return n; }
size_t strcspn(const char *s, const char *e) { size_t n = 0; while (s[n] && !strchr(e, s[n])) n++; return n; }
char *strpbrk(const char *s, const char *e) { s += strcspn(s, e); return *s ? (char *)s : NULL; }
char *strtok(char *s, const char *e)
{
    static char *suite;
    if (!s) s = suite;
    if (!s) return NULL;
    s += strspn(s, e);
    if (!*s) { suite = NULL; return NULL; }
    char *f = s + strcspn(s, e);
    suite = *f ? f + 1 : NULL;
    *f = 0;
    return s;
}
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strncat(char *d, const char *s, size_t n) { char *f = d + strlen(d); while (n-- && *s) *f++ = *s++; *f = 0; return d; }
int strcoll(const char *a, const char *b) { return strcmp(a, b); }
size_t strxfrm(char *d, const char *s, size_t n) { size_t l = strlen(s); if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; } return l; }
void *memchr(const void *s, int c, size_t n) { const u8 *p = s; for (; n; n--, p++) if (*p == (u8)c) return (void *)p; return NULL; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int isprint(int c) { return c >= 32 && c < 127; }
int isgraph(int c) { return c > 32 && c < 127; }
int iscntrl(int c) { return (c >= 0 && c < 32) || c == 127; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
int isblank(int c) { return c == ' ' || c == '\t'; }
int isxdigit(int c) { return isdigit(c) || ((c | 32) >= 'a' && (c | 32) <= 'f'); }
int tolower(int c) { return isupper(c) ? c + 32 : c; }
int toupper(int c) { return islower(c) ? c - 32 : c; }
long atol(const char *s) { return strtol(s, NULL, 10); }
int abs(int v) { return v < 0 ? -v : v; }
long labs(long v) { return v < 0 ? -v : v; }
div_t div(int a, int b) { return (div_t){ a / b, a % b }; }
ldiv_t ldiv(long a, long b) { return (ldiv_t){ a / b, a % b }; }
static void echange(char *a, char *b, size_t n) { while (n--) { char t = *a; *a++ = *b; *b++ = t; } }
/* tri par tas */
void qsort(void *v, size_t n, size_t t, int (*cmp)(const void *, const void *))
{
    char *b = v;
    for (size_t debut = n / 2, fin = n; fin > 1;) {
        if (debut) debut--; else echange(b, b + --fin * t, t);
        for (size_t r = debut, f; (f = 2 * r + 1) < fin; r = f) {
            if (f + 1 < fin && cmp(b + f * t, b + (f + 1) * t) < 0) f++;
            if (cmp(b + r * t, b + f * t) >= 0) break;
            echange(b + r * t, b + f * t, t);
        }
    }
}
void *bsearch(const void *c, const void *v, size_t n, size_t t, int (*cmp)(const void *, const void *))
{
    const char *b = v;
    while (n) {
        const char *m = b + (n / 2) * t;
        int r = cmp(c, m);
        if (!r) return (void *)m;
        if (r > 0) b = m + t, n -= n / 2 + 1; else n /= 2;
    }
    return NULL;
}
static unsigned long graine = 1;
int rand(void) { graine = graine * 1103515245 + 12345; return (graine >> 16) & RAND_MAX; }
void srand(unsigned s) { graine = s; }
void abort(void)
{
    sigset_t s; sigemptyset(&s); sigaddset(&s, SIGABRT); sigprocmask(SIG_UNBLOCK, &s, 0);
    raise(SIGABRT);
    signal(SIGABRT, SIG_DFL); raise(SIGABRT);
    _exit(127);
}
int system(const char *c)
{
    if (!c) return !access("/bin/sh", X_OK);
    struct sigaction ign = { SIG_IGN, 0, 0, 0 }, ai, aq;
    sigset_t chld, ancien; sigemptyset(&chld); sigaddset(&chld, SIGCHLD);
    sigaction(SIGINT, &ign, &ai); sigaction(SIGQUIT, &ign, &aq); sigprocmask(SIG_BLOCK, &chld, &ancien);
    pid_t p = fork();
    int st = -1;
    if (!p) {
        sigaction(SIGINT, &ai, 0); sigaction(SIGQUIT, &aq, 0); sigprocmask(SIG_SETMASK, &ancien, 0);
        execlp("sh", "sh", "-c", c, (char *)0); _exit(127);
    }
    if (p > 0) while (waitpid(p, &st, 0) < 0) if (errno != EINTR) { st = -1; break; }
    sigaction(SIGINT, &ai, 0); sigaction(SIGQUIT, &aq, 0); sigprocmask(SIG_SETMASK, &ancien, 0);
    return st;
}

/* ---------- temps : TZ de la forme NOM[+|-]h, sans heure d'ete ---------- */
char *tzname[2] = { "UTC", "UTC" };
static long decalage;                        /* secondes a l'est de Greenwich */
long timezone;
int daylight;
void tzset(void)
{
    static char nom[8];
    const char *z = getenv("TZ"); int n = 0;
    decalage = 0; timezone = 0; tzname[0] = tzname[1] = "UTC";
    if (!z) return;
    while (isalpha(*z) && n < 7) nom[n++] = *z++;
    nom[n] = 0;
    if (!n) return;
    decalage = -strtol(z, NULL, 10) * 3600;
    tzname[0] = tzname[1] = nom;
    timezone = -decalage;
}
static const char *jours[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *mois[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static long jours_depuis_1970(long a, int m, long j)          /* m de 1 a 12 */
{
    a -= m <= 2;
    long ere = (a >= 0 ? a : a - 399) / 400, ae = a - ere * 400;
    long ja = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    return ere * 146097 + ae * 365 + ae / 4 - ae / 100 + ja - 719468;
}
static void eclate(long t, struct tm *r)
{
    long j = t / 86400, s = t % 86400;
    if (s < 0) s += 86400, j--;
    r->tm_hour = s / 3600; r->tm_min = s / 60 % 60; r->tm_sec = s % 60;
    r->tm_wday = (int)(((j + 4) % 7 + 7) % 7);
    long z = j + 719468, ere = (z >= 0 ? z : z - 146096) / 146097, je = z - ere * 146097;
    long ae = (je - je / 1460 + je / 36524 - je / 146096) / 365, ja = je - (365 * ae + ae / 4 - ae / 100), mp = (5 * ja + 2) / 153;
    int m = mp + (mp < 10 ? 3 : -9);
    long a = ae + ere * 400 + (m <= 2);
    r->tm_mday = ja - (153 * mp + 2) / 5 + 1; r->tm_mon = m - 1; r->tm_year = a - 1900;
    r->tm_yday = j - jours_depuis_1970(a, 1, 1); r->tm_isdst = 0;
}
static struct tm tm_commun;
struct tm *gmtime(const time_t *t) { eclate(*t, &tm_commun); return &tm_commun; }
struct tm *localtime(const time_t *t) { tzset(); eclate(*t + decalage, &tm_commun); return &tm_commun; }
time_t mktime(struct tm *r)
{
    tzset();
    long a = r->tm_year + 1900L + r->tm_mon / 12; int m = r->tm_mon % 12;
    if (m < 0) m += 12, a--;
    long t = jours_depuis_1970(a, m + 1, r->tm_mday) * 86400 + r->tm_hour * 3600L + r->tm_min * 60L + r->tm_sec;
    eclate(t, r);
    return t - decalage;
}
static int jours_dans(int an) { return an % 4 == 0 && (an % 100 || an % 400 == 0) ? 366 : 365; }
size_t strftime(char *d, size_t cap, const char *f, const struct tm *t)
{
    size_t n = 0;
    for (; *f; f++) {
        char b[64]; const char *s = b;
        if (*f != '%') b[0] = *f, b[1] = 0;
        else {
            if (f[1] == 'E' || f[1] == 'O') f++;                /* locale C : les modificateurs sont sans effet */
            switch (*++f) {
            case 'a': snprintf(b, 4, "%s", jours[t->tm_wday]); break;
            case 'A': s = jours[t->tm_wday]; break;
            case 'b': snprintf(b, 4, "%s", mois[t->tm_mon]); break;
            case 'B': s = mois[t->tm_mon]; break;
            case 'c': { char j[4], m[4]; snprintf(j, 4, "%s", jours[t->tm_wday]); snprintf(m, 4, "%s", mois[t->tm_mon]);
                        int k = t->tm_mday;
                        snprintf(b, sizeof b, k < 10 ? "%s %s  %d %02d:%02d:%02d %d" : "%s %s %d %02d:%02d:%02d %d", j, m, k, t->tm_hour, t->tm_min, t->tm_sec, t->tm_year + 1900); break; }
            case 'd': snprintf(b, sizeof b, "%02d", t->tm_mday); break;
            case 'e': snprintf(b, sizeof b, "%2d", t->tm_mday); break;
            case 'H': snprintf(b, sizeof b, "%02d", t->tm_hour); break;
            case 'I': snprintf(b, sizeof b, "%02d", (t->tm_hour + 11) % 12 + 1); break;
            case 'j': snprintf(b, sizeof b, "%03d", t->tm_yday + 1); break;
            case 'm': snprintf(b, sizeof b, "%02d", t->tm_mon + 1); break;
            case 'M': snprintf(b, sizeof b, "%02d", t->tm_min); break;
            case 'p': s = t->tm_hour < 12 ? "AM" : "PM"; break;
            case 'S': snprintf(b, sizeof b, "%02d", t->tm_sec); break;
            case 'U': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - t->tm_wday) / 7); break;
            case 'W': snprintf(b, sizeof b, "%02d", (t->tm_yday + 7 - (t->tm_wday + 6) % 7) / 7); break;
            case 'w': snprintf(b, sizeof b, "%d", t->tm_wday); break;
            case 'x': snprintf(b, sizeof b, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
            case 'X': snprintf(b, sizeof b, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec); break;
            case 'y': snprintf(b, sizeof b, "%02d", t->tm_year % 100); break;
            case 'Y': snprintf(b, sizeof b, "%d", t->tm_year + 1900); break;
            case 'Z': tzset(); s = tzname[0]; break;
            case '%': s = "%"; break;
            case 'C': snprintf(b, sizeof b, "%02d", (t->tm_year + 1900) / 100); break;
            case 'h': snprintf(b, 4, "%s", mois[t->tm_mon]); break;
            case 'n': s = "\n"; break;
            case 't': s = "\t"; break;
            case 'u': snprintf(b, sizeof b, "%d", t->tm_wday ? t->tm_wday : 7); break;
            case 'D': strftime(b, sizeof b, "%m/%d/%y", t); break;
            case 'F': strftime(b, sizeof b, "%Y-%m-%d", t); break;
            case 'r': strftime(b, sizeof b, "%I:%M:%S %p", t); break;
            case 'R': strftime(b, sizeof b, "%H:%M", t); break;
            case 'T': strftime(b, sizeof b, "%H:%M:%S", t); break;
            case 'g': case 'G': case 'V': {      /* semaine ISO 8601 : elle appartient a l'annee de son jeudi */
                int an = t->tm_year + 1900, jeudi = t->tm_yday - (t->tm_wday + 6) % 7 + 3;
                if (jeudi < 0) an--, jeudi += jours_dans(an);
                else if (jeudi >= jours_dans(an)) jeudi -= jours_dans(an), an++;
                snprintf(b, sizeof b, *f == 'G' ? "%d" : "%02d", *f == 'V' ? jeudi / 7 + 1 : *f == 'g' ? an % 100 : an); break; }
            case 'z': { tzset(); long e = decalage, m = (e < 0 ? -e : e) / 60;
                        snprintf(b, sizeof b, "%c%02ld%02ld", e < 0 ? '-' : '+', m / 60, m % 60); break; }
            default: return 0;
            }
        }
        while (*s) { if (n + 1 >= cap) return 0; d[n++] = *s++; }
    }
    if (!cap) return 0;
    d[n] = 0;
    return n;
}
char *asctime(const struct tm *t) { static char b[32]; strftime(b, sizeof b - 1, "%c", t); strcat(b, "\n"); return b; }
char *ctime(const time_t *t) { return asctime(localtime(t)); }
struct tm *gmtime_r(const time_t *t, struct tm *r) { eclate(*t, r); return r; }
struct tm *localtime_r(const time_t *t, struct tm *r) { tzset(); eclate(*t + decalage, r); return r; }
char *asctime_r(const struct tm *t, char *b) { strftime(b, 25, "%c", t); strcat(b, "\n"); return b; }
char *ctime_r(const time_t *t, char *b) { struct tm r; return asctime_r(localtime_r(t, &r), b); }
/* lecture d'une date ; les noms en anglais, comme strftime (locale C) */
static int nombre_borne(const char **s, int min, int max, int largeur, int *v)
{
    int n = 0, k = 0;
    while (isspace(**s)) (*s)++;
    while (k < largeur && isdigit(**s)) n = n * 10 + *(*s)++ - '0', k++;
    if (!k || n < min || n > max) return 0;
    *v = n;
    return 1;
}
static int un_nom(const char **s, const char *const *noms, int nb, int *v)
{
    for (int i = 0; i < nb; i++) {
        size_t l = strlen(noms[i]), k = 0;
        while (k < l && tolower((unsigned char)(*s)[k]) == tolower((unsigned char)noms[i][k])) k++;
        if (k == l) { *s += l; *v = i; return 1; }
        if (k >= 3) { *s += 3; *v = i; return 1; }
    }
    return 0;
}
char *strptime(const char *s, const char *f, struct tm *t)
{
    int siecle = -1, an2 = -1, h12 = -1, pm = -1, v;
    for (; *f; f++) {
        if (isspace(*f)) { while (isspace(*s)) s++; continue; }
        if (*f != '%') { if (*s++ != *f) return NULL; continue; }
        f++;
        if (*f == 'E' || *f == 'O') f++;
        const char *compose = NULL;
        switch (*f) {
        case 'a': case 'A': if (!un_nom(&s, jours, 7, &t->tm_wday)) return NULL; break;
        case 'b': case 'B': case 'h': if (!un_nom(&s, mois, 12, &t->tm_mon)) return NULL; break;
        case 'd': case 'e': if (!nombre_borne(&s, 1, 31, 2, &t->tm_mday)) return NULL; break;
        case 'H': if (!nombre_borne(&s, 0, 23, 2, &t->tm_hour)) return NULL; break;
        case 'I': if (!nombre_borne(&s, 1, 12, 2, &h12)) return NULL; break;
        case 'M': if (!nombre_borne(&s, 0, 59, 2, &t->tm_min)) return NULL; break;
        case 'S': if (!nombre_borne(&s, 0, 60, 2, &t->tm_sec)) return NULL; break;
        case 'm': if (!nombre_borne(&s, 1, 12, 2, &v)) return NULL; t->tm_mon = v - 1; break;
        case 'j': if (!nombre_borne(&s, 1, 366, 3, &v)) return NULL; t->tm_yday = v - 1; break;
        case 'y': if (!nombre_borne(&s, 0, 99, 2, &an2)) return NULL; break;
        case 'C': if (!nombre_borne(&s, 0, 99, 2, &siecle)) return NULL; break;
        case 'Y': if (!nombre_borne(&s, 0, 9999, 4, &v)) return NULL; t->tm_year = v - 1900; break;
        case 'U': case 'W': if (!nombre_borne(&s, 0, 53, 2, &v)) return NULL; break;
        case 'w': if (!nombre_borne(&s, 0, 6, 1, &t->tm_wday)) return NULL; break;
        case 'p': { static const char *const ap[] = { "AM", "PM" }; while (isspace(*s)) s++; if (!un_nom(&s, ap, 2, &pm)) return NULL; break; }
        case 'n': case 't': while (isspace(*s)) s++; break;
        case '%': if (*s++ != '%') return NULL; break;
        case 'D': case 'x': compose = "%m/%d/%y"; break;
        case 'R': compose = "%H:%M"; break;
        case 'T': case 'X': compose = "%H:%M:%S"; break;
        case 'r': compose = "%I:%M:%S %p"; break;
        case 'c': compose = "%a %b %d %H:%M:%S %Y"; break;
        case 'F': compose = "%Y-%m-%d"; break;
        default: return NULL;
        }
        if (compose && !(s = strptime(s, compose, t))) return NULL;
    }
    if (siecle >= 0) t->tm_year = siecle * 100 + (an2 >= 0 ? an2 : 0) - 1900;
    else if (an2 >= 0) t->tm_year = an2 < 69 ? an2 + 100 : an2;
    if (h12 >= 0) t->tm_hour = h12 % 12 + (pm == 1 ? 12 : 0);
    else if (pm == 1 && t->tm_hour < 12) t->tm_hour += 12;
    return (char *)s;
}
clock_t clock(void) { struct tms t; times(&t); return t.tms_utime + t.tms_stime; }

/* ---------- comptes : /etc/passwd et /etc/group ---------- */
static int champs(char *l, char **c, int n)
{
    int k = 0;
    l[strcspn(l, "\n")] = 0;
    while (k < n) { c[k++] = l; if (!(l = strchr(l, ':'))) break; *l++ = 0; }
    return k;
}
static FILE *fpw, *fgr;
void setpwent(void) { if (fpw) rewind(fpw); }
void endpwent(void) { if (fpw) fclose(fpw); fpw = NULL; }
struct passwd *getpwent(void)
{
    static struct passwd p; static char l[256]; char *c[7];
    if (!fpw && !(fpw = fopen("/etc/passwd", "r"))) return NULL;
    while (fgets(l, sizeof l, fpw)) if (champs(l, c, 7) == 7) {
        p = (struct passwd){ c[0], c[1], atoi(c[2]), atoi(c[3]), c[4], c[5], c[6] };
        return &p;
    }
    return NULL;
}
static struct passwd *cherche_pw(const char *nom, uid_t u)
{
    struct passwd *p;
    endpwent();
    while ((p = getpwent())) if (nom ? !strcmp(p->pw_name, nom) : p->pw_uid == u) break;
    endpwent();
    return p;
}
struct passwd *getpwnam(const char *n) { return cherche_pw(n, 0); }
struct passwd *getpwuid(uid_t u) { return cherche_pw(NULL, u); }
void setgrent(void) { if (fgr) rewind(fgr); }
void endgrent(void) { if (fgr) fclose(fgr); fgr = NULL; }
struct group *getgrent(void)
{
    static struct group g; static char l[256]; static char *membres[NGROUPS_MAX + 1]; char *c[4];
    if (!fgr && !(fgr = fopen("/etc/group", "r"))) return NULL;
    while (fgets(l, sizeof l, fgr)) if (champs(l, c, 4) == 4) {
        int n = 0;
        for (char *m = c[3]; *m && n < NGROUPS_MAX;) { membres[n++] = m; m += strcspn(m, ","); if (*m) *m++ = 0; }
        membres[n] = NULL;
        g = (struct group){ c[0], c[1], atoi(c[2]), membres };
        return &g;
    }
    return NULL;
}
static struct group *cherche_gr(const char *nom, gid_t id)
{
    struct group *g;
    endgrent();
    while ((g = getgrent())) if (nom ? !strcmp(g->gr_name, nom) : g->gr_gid == id) break;
    endgrent();
    return g;
}
/* les formes reentrantes : la ligne et les membres sont ranges dans le tampon de l'appelant */
static int cherche_r(const char *chemin, const char *nom, unsigned id, int nchamps, char *tampon, size_t n, char **c)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return errno;
    char l[512];
    int e = -1;                                     /* -1 : absent */
    while (fgets(l, sizeof l, f)) {
        char copie[512];
        strcpy(copie, l);
        if (champs(copie, c, nchamps) != nchamps || (nom ? strcmp(c[0], nom) : (unsigned)atoi(c[2]) != id)) continue;
        if (strlen(l) + 1 > n) e = ERANGE;
        else { strcpy(tampon, l); champs(tampon, c, nchamps); e = 0; }
        break;
    }
    fclose(f);
    return e;
}
static int pw_r(const char *nom, uid_t u, struct passwd *p, char *t, size_t n, struct passwd **r)
{
    char *c[7];
    int e = cherche_r("/etc/passwd", nom, u, 7, t, n, c);
    *r = NULL;
    if (e) return e < 0 ? 0 : e;
    *p = (struct passwd){ c[0], c[1], atoi(c[2]), atoi(c[3]), c[4], c[5], c[6] };
    *r = p;
    return 0;
}
int getpwnam_r(const char *nom, struct passwd *p, char *t, size_t n, struct passwd **r) { return pw_r(nom, 0, p, t, n, r); }
int getpwuid_r(uid_t u, struct passwd *p, char *t, size_t n, struct passwd **r) { return pw_r(NULL, u, p, t, n, r); }
static int gr_r(const char *nom, gid_t id, struct group *g, char *t, size_t n, struct group **r)
{
    char *c[4];
    int e = cherche_r("/etc/group", nom, id, 4, t, n, c);
    *r = NULL;
    if (e) return e < 0 ? 0 : e;
    /* le tableau des membres se loge apres la ligne, aligne */
    size_t pris = c[3] + strlen(c[3]) + 1 - t, debut = (pris + 7) & ~(size_t)7;
    int nb = 0;
    for (const char *m = c[3]; *m; m += strcspn(m, ","), m += *m == ',') nb++;
    if (debut + (nb + 1) * sizeof(char *) > n) return ERANGE;
    char **membres = (char **)(t + debut);
    int k = 0;
    for (char *m = c[3]; *m; ) { membres[k++] = m; m += strcspn(m, ","); if (*m) *m++ = 0; }
    membres[k] = NULL;
    *g = (struct group){ c[0], c[1], atoi(c[2]), membres };
    *r = g;
    return 0;
}
int getgrnam_r(const char *nom, struct group *g, char *t, size_t n, struct group **r) { return gr_r(nom, 0, g, t, n, r); }
int getgrgid_r(gid_t id, struct group *g, char *t, size_t n, struct group **r) { return gr_r(NULL, id, g, t, n, r); }
struct group *getgrnam(const char *n) { return cherche_gr(n, 0); }
struct group *getgrgid(gid_t g) { return cherche_gr(NULL, g); }
int getgroups(int n, gid_t *g) { return syscall(SYS_getgroups, n, (long)g, 0); }
int setgroups(size_t n, const gid_t *g) { return syscall(SYS_setgroups, n, (long)g, 0); }
char *getlogin(void) { return getenv("LOGNAME"); }
char *cuserid(char *d)
{
    static char b[L_cuserid];
    struct passwd *p = getpwuid(geteuid());
    if (!d) d = b;
    if (!p) { *d = 0; return NULL; }
    strncpy(d, p->pw_name, L_cuserid - 1); d[L_cuserid - 1] = 0;
    return d;
}
char *ctermid(char *d) { static char b[L_ctermid]; return strcpy(d ? d : b, "/dev/tty"); }
char *ttyname(int fd)
{
    static char pts[] = "/dev/pts/0";
    struct stat s;
    if (!isatty(fd) || fstat(fd, &s)) return NULL;
    if (s.st_rdev >= 16 && s.st_rdev < 24) { pts[9] = (char)('0' + s.st_rdev - 16); return pts; }
    return "/dev/tty";
}

/* ---------- appels derives et terminal ---------- */
int creat(const char *p, mode_t m) { return open(p, O_WRONLY | O_CREAT | O_TRUNC, m); }
int execl(const char *p, const char *a0, ...)
{
    const char *v[32]; int n = 1; va_list a; va_start(a, a0); v[0] = a0;
    while (n < 31 && (v[n] = va_arg(a, const char *))) n++;
    v[31] = NULL; va_end(a);
    return execv(p, (char *const *)v);
}
int execle(const char *p, const char *a0, ...)
{
    const char *v[32]; int n = 1; va_list a; va_start(a, a0); v[0] = a0;
    while (n < 31 && (v[n] = va_arg(a, const char *))) n++;
    v[31] = NULL;
    char *const *env = va_arg(a, char *const *);
    va_end(a);
    return execve(p, (char *const *)v, env);
}
speed_t cfgetispeed(const struct termios *t) { return t->c_ispeed; }
speed_t cfgetospeed(const struct termios *t) { return t->c_ospeed; }
int cfsetispeed(struct termios *t, speed_t v) { t->c_ispeed = v; return 0; }
int cfsetospeed(struct termios *t, speed_t v) { t->c_ospeed = v; return 0; }
int tcflush(int f, int q) { return syscall(SYS_ioctl, f, TCFLSH, q); }
int tcdrain(int f) { return syscall(SYS_ioctl, f, TCSBRK, 1); }
int tcflow(int f, int q) { return syscall(SYS_ioctl, f, TCXONC, q); }
int tcsendbreak(int f, int d) { (void)d; return syscall(SYS_ioctl, f, TCSBRK, 0); }

/* ---------- configuration, locale, sauts ---------- */
long sysconf(int n)
{
    static const long v[] = { ARG_MAX, 64, CLK_TCK, NGROUPS_MAX, OPEN_MAX, FOPEN_MAX, 7, 1, 1, _POSIX_VERSION };
    switch (n) {
    case _SC_REALTIME_SIGNALS: case _SC_TIMERS: case _SC_MONOTONIC_CLOCK: case _SC_PRIORITY_SCHEDULING: return 200112L;
    case _SC_RTSIG_MAX: return RTSIG_MAX;
    case _SC_SIGQUEUE_MAX: return SIGQUEUE_MAX;
    case _SC_TIMER_MAX: return TIMER_MAX;
    case _SC_DELAYTIMER_MAX: return DELAYTIMER_MAX;
    case _SC_PAGESIZE: return PAGE_TAILLE;
    case _SC_THREAD_STACK_MIN: return PTHREAD_STACK_MIN;
    case _SC_THREAD_THREADS_MAX: return PTHREAD_THREADS_MAX;
    case _SC_THREAD_KEYS_MAX: return PTHREAD_KEYS_MAX;
    case _SC_THREAD_DESTRUCTOR_ITERATIONS: return PTHREAD_DESTRUCTOR_ITERATIONS;
    case _SC_SEM_NSEMS_MAX: return -1;      /* pas de limite */
    case _SC_SEM_VALUE_MAX: return 32767;
    case _SC_MQ_OPEN_MAX: return 32;
    case _SC_MQ_PRIO_MAX: return 32768;
    case _SC_AIO_MAX: return 64;
    case _SC_AIO_LISTIO_MAX: return 64;
    case _SC_AIO_PRIO_DELTA_MAX: return 0;
    }
    if (n >= _SC_THREADS && n <= _SC_THREAD_ATTR_STACKSIZE) return 200112L;
    if (n < 0 || n > _SC_VERSION) { errno = EINVAL; return -1; }
    return v[n];
}
static long conf(int n)
{
    static const long v[] = { 32767, 255, 1024, NAME_MAX, PATH_MAX - 1, PIPE_BUF, 1, 1, _POSIX_VDISABLE };
    if (n < 0 || n > _PC_VDISABLE) { errno = EINVAL; return -1; }
    return v[n];
}
long pathconf(const char *p, int n) { struct stat s; return stat(p, &s) ? -1 : conf(n); }
long fpathconf(int f, int n) { struct stat s; return fstat(f, &s) ? -1 : conf(n); }
char *setlocale(int c, const char *l)
{
    if (c < LC_ALL || c > LC_MESSAGES) return NULL;
    return !l || !*l || !strcmp(l, "C") || !strcmp(l, "POSIX") ? "C" : NULL;
}
struct lconv *localeconv(void) { static struct lconv l = { ".", "", "" }; return &l; }
void __garde_masque(sigjmp_buf e, int garde) { e->a_masque = garde; if (garde) sigprocmask(SIG_BLOCK, 0, &e->masque); }
void siglongjmp(sigjmp_buf e, int v) { if (e->a_masque) sigprocmask(SIG_SETMASK, &e->masque, 0); longjmp(e->j, v); }
