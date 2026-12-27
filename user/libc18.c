/* conversions, montants, comptes ouverts, base cle-valeur, expansion de mots, flux larges */
#include <libc.h>
#include <posix.h>
#include <string.h>
#include <fcntl.h>
#include <wchar.h>
#include <iconv.h>
#include <monetary.h>
#include <utmpx.h>
#include <ndbm.h>
#include <wordexp.h>
#include <locale.h>

/* ---------- iconv ---------- */
enum { C_ASCII = 1, C_LATIN1, C_UTF8, C_UTF16LE, C_UTF16BE, C_UTF32LE, C_UTF32BE };
struct __iconv { int de, vers, ignore; };
static int code_de(const char *n, int *ignore)
{
    static const struct { const char *n; int c; } t[] = { { "USASCII", C_ASCII }, { "ASCII", C_ASCII }, { "ANSIX3.41968", C_ASCII }, { "646", C_ASCII },
        { "ISO88591", C_LATIN1 }, { "LATIN1", C_LATIN1 }, { "UTF8", C_UTF8 }, { "UTF16LE", C_UTF16LE }, { "UTF16BE", C_UTF16BE }, { "UTF16", C_UTF16BE },
        { "UTF32LE", C_UTF32LE }, { "UTF32BE", C_UTF32BE }, { "UTF32", C_UTF32BE } };
    char x[32];
    int k = 0;
    if (!*n) return C_ASCII;                /* le jeu de la locale C */
    for (; *n && *n != '/' && k < 31; n++) if (*n != '-' && *n != '_') x[k++] = toupper((unsigned char)*n);
    x[k] = 0;
    if (ignore && strstr(n, "IGNORE")) *ignore = 1;
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strcmp(x, t[i].n)) return t[i].c;
    return 0;
}
iconv_t iconv_open(const char *vers, const char *de)
{
    struct __iconv c = { 0 };
    c.vers = code_de(vers, &c.ignore); c.de = code_de(de, NULL);
    if (!c.vers || !c.de) { errno = EINVAL; return (iconv_t)-1; }
    struct __iconv *p = malloc(sizeof *p);
    if (!p) return (iconv_t)-1;
    *p = c;
    return p;
}
int iconv_close(iconv_t c) { free(c); return 0; }
/* octets lus, 0 si la suite est incomplete, -1 si elle est fausse */
static int lit_car(int code, const unsigned char *s, size_t n, unsigned *c)
{
    switch (code) {
    case C_ASCII: if (*s > 127) return -1; *c = *s; return 1;
    case C_LATIN1: *c = *s; return 1;
    case C_UTF8: {
        int l = *s < 0x80 ? 1 : *s >= 0xc2 && *s < 0xe0 ? 2 : (*s & 0xf0) == 0xe0 ? 3 : *s >= 0xf0 && *s < 0xf5 ? 4 : -1;
        if (l < 0) return -1;
        unsigned v = l == 1 ? *s : *s & (0x7f >> l);
        for (int i = 1; i < l; i++) { if ((size_t)i >= n) return 0; if ((s[i] & 0xc0) != 0x80) return -1; v = v << 6 | (s[i] & 0x3f); }
        if ((l == 3 && (v < 0x800 || (v >= 0xd800 && v < 0xe000))) || (l == 4 && (v < 0x10000 || v > 0x10ffff))) return -1;
        *c = v;
        return l;
    }
    case C_UTF16LE: case C_UTF16BE: {
        int b = code == C_UTF16BE;
        if (n < 2) return 0;
        unsigned u = b ? s[0] << 8 | s[1] : s[1] << 8 | s[0];
        if (u >= 0xdc00 && u < 0xe000) return -1;
        if (u < 0xd800 || u >= 0xe000) { *c = u; return 2; }
        if (n < 4) return 0;
        unsigned v = b ? s[2] << 8 | s[3] : s[3] << 8 | s[2];
        if (v < 0xdc00 || v >= 0xe000) return -1;
        *c = 0x10000 + ((u - 0xd800) << 10) + (v - 0xdc00);
        return 4;
    }
    default:
        if (n < 4) return 0;
        *c = code == C_UTF32BE ? (unsigned)s[0] << 24 | s[1] << 16 | s[2] << 8 | s[3] : (unsigned)s[3] << 24 | s[2] << 16 | s[1] << 8 | s[0];
        return *c > 0x10ffff || (*c >= 0xd800 && *c < 0xe000) ? -1 : 4;
    }
}
/* octets ecrits dans d (4 au plus), -1 si le caractere n'existe pas dans le jeu */
static int ecrit_car(int code, unsigned c, unsigned char *d)
{
    switch (code) {
    case C_ASCII: case C_LATIN1: if (c > (code == C_ASCII ? 127u : 255u)) return -1; *d = c; return 1;
    case C_UTF8:
        if (c < 0x80) { *d = c; return 1; }
        if (c < 0x800) { d[0] = 0xc0 | c >> 6; d[1] = 0x80 | (c & 63); return 2; }
        if (c < 0x10000) { d[0] = 0xe0 | c >> 12; d[1] = 0x80 | (c >> 6 & 63); d[2] = 0x80 | (c & 63); return 3; }
        d[0] = 0xf0 | c >> 18; d[1] = 0x80 | (c >> 12 & 63); d[2] = 0x80 | (c >> 6 & 63); d[3] = 0x80 | (c & 63); return 4;
    case C_UTF16LE: case C_UTF16BE: {
        int b = code == C_UTF16BE, n = 2;
        unsigned u = c;
        if (c >= 0x10000) { u = 0xd800 + ((c - 0x10000) >> 10); unsigned v = 0xdc00 + ((c - 0x10000) & 1023); d[2 + !b] = v >> 8; d[2 + b] = v; n = 4; }
        d[!b] = u >> 8; d[b] = u;
        return n;
    }
    default:
        for (int i = 0; i < 4; i++) d[code == C_UTF32BE ? 3 - i : i] = c >> (8 * i);
        return 4;
    }
}
size_t iconv(iconv_t c, char **e, size_t *ne, char **s, size_t *ns)
{
    if (!e || !*e) return 0;                /* aucun etat a remettre a zero */
    size_t irreversibles = 0;
    int faux = 0;
    while (*ne) {
        unsigned x;
        unsigned char t[4];
        int l = lit_car(c->de, (const unsigned char *)*e, *ne, &x);
        if (l <= 0) {
            if (l < 0 && c->ignore) { ++*e; --*ne; faux = 1; continue; }
            errno = l ? EILSEQ : EINVAL;
            return (size_t)-1;
        }
        int m = ecrit_car(c->vers, x, t);
        if (m < 0) {
            if (c->ignore) { *e += l; *ne -= l; faux = 1; continue; }
            m = ecrit_car(c->vers, '?', t);
            irreversibles++;
        }
        if ((size_t)m > *ns) { errno = E2BIG; return (size_t)-1; }
        memcpy(*s, t, m);
        *s += m; *ns -= m; *e += l; *ne -= l;
    }
    if (faux) { errno = EILSEQ; return (size_t)-1; }
    return irreversibles;
}

/* ---------- strfmon : locale C, sans symbole ni separateur de milliers ---------- */
static ssize_t montant(char *d, size_t cap, const char *f, va_list a)
{
    size_t n = 0;
#define MET(c) do { if (n + 1 >= cap) goto plein; d[n++] = (c); } while (0)
    if (!cap) goto plein;
    while (*f) {
        if (*f != '%') { MET(*f); f++; continue; }
        if (*++f == '%') { MET('%'); f++; continue; }
        int gauche = 0, parentheses = 0;
        for (;; f++) {
            if (*f == '=') { if (!f[1]) goto faux; f++; }
            else if (*f == '^' || *f == '!' || *f == '+') { }
            else if (*f == '(') parentheses = 1;
            else if (*f == '-') gauche = 1;
            else break;
        }
        int largeur = 0, entier = -1, prec = 2;
        while (isdigit((unsigned char)*f)) largeur = largeur * 10 + *f++ - '0';
        if (*f == '#') { f++; entier = 0; while (isdigit((unsigned char)*f)) entier = entier * 10 + *f++ - '0'; }
        if (*f == '.') { f++; prec = 0; while (isdigit((unsigned char)*f)) prec = prec * 10 + *f++ - '0'; }
        if (*f != 'n' && *f != 'i') goto faux;
        f++;
        double v = va_arg(a, double);
        int moins = v < 0;
        if (moins) v = -v;
        if (prec > 40 || entier > 100 || largeur > 500) goto plein;
        char t[400], c[600];
        int l = snprintf(t, sizeof t, "%.*f", prec, v), point = 0, k = 0;
        while (t[point] && t[point] != '.') point++;
        if (moins) c[k++] = parentheses ? '(' : '-';
        else if (entier >= 0) c[k++] = ' ';
        for (int i = point; i < entier; i++) c[k++] = ' ';
        memcpy(c + k, t, l); k += l;
        if (parentheses) c[k++] = moins ? ')' : ' ';
        for (int i = k; !gauche && i < largeur; i++) MET(' ');
        for (int i = 0; i < k; i++) MET(c[i]);
        for (int i = k; gauche && i < largeur; i++) MET(' ');
    }
    d[n] = 0;
    return n;
plein:
    errno = E2BIG;
    return -1;
faux:
    errno = EINVAL;
    return -1;
#undef MET
}
ssize_t strfmon(char *d, size_t n, const char *f, ...) { va_list a; va_start(a, f); ssize_t r = montant(d, n, f, a); va_end(a); return r; }
ssize_t strfmon_l(char *d, size_t n, locale_t l, const char *f, ...) { (void)l; va_list a; va_start(a, f); ssize_t r = montant(d, n, f, a); va_end(a); return r; }

/* ---------- utmpx ---------- */
#define UTMPX "/var/run/utmpx"
static int ut_fd = -1;
static struct utmpx ut;
static int ut_ouvre(void)
{
    if (ut_fd < 0) {
        ut_fd = open(UTMPX, O_RDWR | O_CLOEXEC);
        if (ut_fd < 0) ut_fd = open(UTMPX, O_RDONLY | O_CLOEXEC);
    }
    return ut_fd;
}
void setutxent(void) { if (ut_fd >= 0) lseek(ut_fd, 0, SEEK_SET); }
void endutxent(void) { if (ut_fd >= 0) close(ut_fd); ut_fd = -1; }
struct utmpx *getutxent(void) { return ut_ouvre() >= 0 && read(ut_fd, &ut, sizeof ut) == sizeof ut ? &ut : NULL; }
static int est_processus(int t) { return t >= INIT_PROCESS && t <= DEAD_PROCESS; }
struct utmpx *getutxid(const struct utmpx *q)
{
    struct utmpx c = *q;
    while (getutxent())
        if (est_processus(c.ut_type) ? est_processus(ut.ut_type) && !memcmp(ut.ut_id, c.ut_id, sizeof c.ut_id) : ut.ut_type == c.ut_type) return &ut;
    return NULL;
}
struct utmpx *getutxline(const struct utmpx *q)
{
    struct utmpx c = *q;
    while (getutxent()) if ((ut.ut_type == LOGIN_PROCESS || ut.ut_type == USER_PROCESS) && !strncmp(ut.ut_line, c.ut_line, sizeof c.ut_line)) return &ut;
    return NULL;
}
struct utmpx *pututxline(const struct utmpx *q)
{
    struct utmpx c = *q;
    int f = open(UTMPX, O_WRONLY | O_CREAT, 0644);        /* seul le proprietaire du fichier ecrit */
    if (f < 0) return NULL;
    close(f);
    endutxent();
    if (ut_ouvre() < 0) return NULL;
    off_t ou = getutxid(&c) ? lseek(ut_fd, -(off_t)sizeof ut, SEEK_CUR) : lseek(ut_fd, 0, SEEK_END);
    if (ou < 0 || write(ut_fd, &c, sizeof c) != sizeof c) return NULL;
    ut = c;
    return &ut;
}

/* ---------- ndbm : tout est charge en memoire, ecrit a la fermeture et apres chaque changement ---------- */
struct paire { datum c, v; };
struct __dbm { char *fichier; int ecriture, erreur, n, parcours; mode_t mode; struct paire *p; void *rendu; };
static void *copie_d(datum d) { void *p = malloc(d.dsize ? d.dsize : 1); if (p) memcpy(p, d.dptr, d.dsize); return p; }
static int cherche(DBM *b, datum c)
{
    for (int i = 0; i < b->n; i++) if (b->p[i].c.dsize == c.dsize && !memcmp(b->p[i].c.dptr, c.dptr, c.dsize)) return i;
    return -1;
}
static int sauve(DBM *b)
{
    FILE *f = fopen(b->fichier, "w");
    if (!f) { b->erreur = 1; return -1; }
    for (int i = 0; i < b->n; i++) {
        size_t l[2] = { b->p[i].c.dsize, b->p[i].v.dsize };
        fwrite(l, sizeof l, 1, f);
        fwrite(b->p[i].c.dptr, 1, l[0], f);
        fwrite(b->p[i].v.dptr, 1, l[1], f);
    }
    if (ferror(f) | fclose(f)) { b->erreur = 1; return -1; }
    return 0;
}
static int ajoute_paire(DBM *b, datum c, datum v)
{
    struct paire *p = realloc(b->p, (b->n + 1) * sizeof *p);
    if (!p) return -1;
    b->p = p;
    p[b->n] = (struct paire){ { copie_d(c), c.dsize }, { copie_d(v), v.dsize } };
    if (!p[b->n].c.dptr || !p[b->n].v.dptr) return -1;
    b->n++;
    return 0;
}
DBM *dbm_open(const char *nom, int drapeaux, mode_t mode)
{
    DBM *b = calloc(1, sizeof *b);
    char *pag = NULL;
    if (!b || asprintf(&b->fichier, "%s.pag", nom) < 0 || asprintf(&pag, "%s.dir", nom) < 0) return NULL;
    b->ecriture = (drapeaux & O_ACCMODE) != O_RDONLY;
    int f = open(b->fichier, b->ecriture ? (drapeaux & ~O_ACCMODE) | O_RDWR : O_RDONLY, mode);
    if (f < 0) goto non;
    /* le fichier .dir n'est qu'une marque : tout est dans .pag */
    if (b->ecriture) { int d = open(pag, O_WRONLY | O_CREAT, mode); if (d >= 0) close(d); }
    FILE *s = fdopen(f, "r");
    if (!s) { close(f); goto non; }
    size_t l[2];
    while (fread(l, sizeof l, 1, s) == 1) {
        if (l[0] > 1 << 20 || l[1] > 1 << 20) break;
        datum c = { malloc(l[0] + 1), l[0] }, v = { malloc(l[1] + 1), l[1] };
        if (!c.dptr || !v.dptr || fread(c.dptr, 1, l[0], s) != l[0] || fread(v.dptr, 1, l[1], s) != l[1] || ajoute_paire(b, c, v)) { b->erreur = 1; break; }
        free(c.dptr); free(v.dptr);
    }
    fclose(s);
    free(pag);
    return b;
non:
    free(pag); free(b->fichier); free(b);
    return NULL;
}
void dbm_close(DBM *b)
{
    for (int i = 0; i < b->n; i++) free(b->p[i].c.dptr), free(b->p[i].v.dptr);
    free(b->p); free(b->fichier); free(b);
}
datum dbm_fetch(DBM *b, datum c)
{
    int i = cherche(b, c);
    return i < 0 ? (datum){ NULL, 0 } : b->p[i].v;
}
int dbm_store(DBM *b, datum c, datum v, int mode)
{
    if (!b->ecriture) { errno = EPERM; b->erreur = 1; return -1; }
    int i = cherche(b, c);
    if (i < 0) { if (ajoute_paire(b, c, v)) { b->erreur = 1; return -1; } }
    else {
        if (mode == DBM_INSERT) return 1;
        void *n = copie_d(v);
        if (!n) { b->erreur = 1; return -1; }
        free(b->p[i].v.dptr);
        b->p[i].v = (datum){ n, v.dsize };
    }
    return sauve(b);
}
int dbm_delete(DBM *b, datum c)
{
    int i = b->ecriture ? cherche(b, c) : -1;
    if (i < 0) return -1;
    free(b->p[i].c.dptr); free(b->p[i].v.dptr);
    memmove(b->p + i, b->p + i + 1, (--b->n - i) * sizeof *b->p);
    return sauve(b);
}
datum dbm_nextkey(DBM *b) { return b->parcours < b->n ? b->p[b->parcours++].c : (datum){ NULL, 0 }; }
datum dbm_firstkey(DBM *b) { b->parcours = 0; return dbm_nextkey(b); }
int dbm_error(DBM *b) { return b->erreur; }
int dbm_clearerr(DBM *b) { b->erreur = 0; return 0; }

/* ---------- wordexp ---------- */
/* caracteres interdits hors des guillemets, et presence d'une substitution de commande */
static int examine(const char *s, int sans_cmd)
{
    int q = 0, prof = 0;
    for (; *s; s++) {
        if (q == '\'') { if (*s == '\'') q = 0; continue; }
        if (*s == '\\') { if (s[1]) s++; continue; }
        if (sans_cmd && (*s == '`' || (*s == '$' && s[1] == '(' && s[2] != '('))) return WRDE_CMDSUB;
        if (*s == '"') { q = q ? 0 : '"'; continue; }
        if (*s == '\'' && !q) { q = '\''; continue; }
        if (*s == '$' && (s[1] == '(' || s[1] == '{')) { prof++; s++; continue; }
        if (prof && (*s == '(' || *s == '{')) { prof++; continue; }
        if (prof && (*s == ')' || *s == '}')) { prof--; continue; }
        if (!q && !prof && strchr("\n|&;<>(){}", *s)) return WRDE_BADCHAR;
    }
    return q ? WRDE_SYNTAX : 0;
}
void wordfree(wordexp_t *w)
{
    if (!w->we_wordv) return;
    for (size_t i = 0; i < w->we_wordc; i++) free(w->we_wordv[w->we_offs + i]);
    free(w->we_wordv);
    w->we_wordv = NULL; w->we_wordc = 0;
}
int wordexp(const char *mots, wordexp_t *w, int fl)
{
    int e = examine(mots, fl & WRDE_NOCMD);
    if (e) return e;
    if (fl & WRDE_REUSE && !(fl & WRDE_APPEND)) wordfree(w);
    size_t debut = fl & WRDE_DOOFFS ? w->we_offs : 0;
    /* le shell developpe les mots puis les ecrit separes par des octets nuls */
    char *script;
    if (asprintf(&script, "%s%sfor __m in %s\ndo printf '%%s\\0' \"$__m\"\ndone", fl & WRDE_UNDEF ? "set -u\n" : "",
                 fl & WRDE_SHOWERR ? "" : "exec 2>/dev/null\n", mots) < 0) return WRDE_NOSPACE;
    int t[2];
    if (pipe(t)) { free(script); return WRDE_NOSPACE; }
    pid_t p = fork();
    if (!p) {
        dup2(t[1], 1); close(t[0]); close(t[1]);
        execl("/bin/sh", "sh", "-c", script, (char *)NULL);
        _exit(127);
    }
    close(t[1]); free(script);
    if (p < 0) { close(t[0]); return WRDE_NOSPACE; }
    char *s = NULL;
    size_t n = 0, cap = 0;
    ssize_t k;
    do {
        if (n + 512 >= cap) { char *x = realloc(s, cap = cap * 2 + 1024); if (!x) break; s = x; }
        k = read(t[0], s + n, cap - n);
        if (k > 0) n += k;
    } while (k > 0 || (k < 0 && errno == EINTR));
    close(t[0]);
    int statut = 0;
    while (waitpid(p, &statut, 0) < 0 && errno == EINTR) { }
    if (statut) { free(s); return fl & WRDE_UNDEF && !strstr(mots, "$(") ? WRDE_BADVAL : WRDE_SYNTAX; }
    size_t nb = 0, deja = fl & WRDE_APPEND ? w->we_wordc : 0;
    for (size_t i = 0; i < n; i++) nb += !s[i];
    char **v = malloc((debut + deja + nb + 1) * sizeof *v);
    if (!v) { free(s); return WRDE_NOSPACE; }
    for (size_t i = 0; i < debut; i++) v[i] = NULL;
    if (deja) memcpy(v + debut, w->we_wordv + w->we_offs, deja * sizeof *v);
    char *m = s;
    for (size_t i = 0; i < nb; i++) { v[debut + deja + i] = strdup(m); m += strlen(m) + 1; }
    v[debut + deja + nb] = NULL;
    free(s);
    if (fl & WRDE_APPEND) free(w->we_wordv);
    w->we_wordv = v; w->we_wordc = deja + nb; w->we_offs = debut;
    return 0;
}

/* ---------- flux larges : un caractere vaut un octet ---------- */
int fwide(FILE *f, int mode) { (void)f; return mode > 0 ? 1 : mode < 0 ? -1 : 0; }      /* pas d'orientation memorisee */
wint_t fgetwc(FILE *f) { int c = fgetc(f); return c == EOF ? WEOF : (wint_t)c; }
wint_t getwc(FILE *f) { return fgetwc(f); }
wint_t getwchar(void) { return fgetwc(stdin); }
wint_t fputwc(wchar_t c, FILE *f) { if ((unsigned)c > 255) { errno = EILSEQ; return WEOF; } return fputc(c, f) == EOF ? WEOF : (wint_t)c; }
wint_t putwc(wchar_t c, FILE *f) { return fputwc(c, f); }
wint_t putwchar(wchar_t c) { return fputwc(c, stdout); }
wint_t ungetwc(wint_t c, FILE *f) { return c == WEOF || c > 255 || ungetc(c, f) == EOF ? WEOF : c; }
wchar_t *fgetws(wchar_t *d, int n, FILE *f)
{
    int i = 0, c = 0;
    while (i < n - 1 && (c = fgetc(f)) != EOF) { d[i++] = c; if (c == '\n') break; }
    if (!i && c == EOF) return NULL;
    d[i] = 0;
    return d;
}
int fputws(const wchar_t *s, FILE *f) { while (*s) if (fputwc(*s++, f) == WEOF) return -1; return 0; }
static char *etroit(const wchar_t *s)
{
    size_t n = wcslen(s);
    char *d = malloc(n + 1);
    for (size_t i = 0; d && i <= n; i++) { if ((unsigned)s[i] > 255) { free(d); errno = EILSEQ; return NULL; } d[i] = s[i]; }
    return d;
}
int vfwprintf(FILE *f, const wchar_t *m, va_list a)
{
    char *e = etroit(m);
    if (!e) return -1;
    int r = vfprintf(f, e, a);
    free(e);
    return r;
}
int vwprintf(const wchar_t *m, va_list a) { return vfwprintf(stdout, m, a); }
int fwprintf(FILE *f, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwprintf(f, m, a); va_end(a); return r; }
int wprintf(const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwprintf(stdout, m, a); va_end(a); return r; }
int vswprintf(wchar_t *d, size_t n, const wchar_t *m, va_list a)
{
    char *e = etroit(m), *t = NULL;
    if (!e) return -1;
    int r = vasprintf(&t, e, a);
    free(e);
    if (r < 0) return -1;
    if ((size_t)r >= n) { if (n) d[0] = 0; free(t); errno = EOVERFLOW; return -1; }
    for (int i = 0; i <= r; i++) d[i] = (unsigned char)t[i];
    free(t);
    return r;
}
int swprintf(wchar_t *d, size_t n, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vswprintf(d, n, m, a); va_end(a); return r; }
int vfwscanf(FILE *f, const wchar_t *m, va_list a)
{
    char *e = etroit(m);
    if (!e) return EOF;
    int r = vfscanf(f, e, a);
    free(e);
    return r;
}
int vwscanf(const wchar_t *m, va_list a) { return vfwscanf(stdin, m, a); }
int vswscanf(const wchar_t *s, const wchar_t *m, va_list a)
{
    char *t = etroit(s), *e = etroit(m);
    int r = t && e ? vsscanf(t, e, a) : EOF;
    free(t); free(e);
    return r;
}
int fwscanf(FILE *f, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwscanf(f, m, a); va_end(a); return r; }
int wscanf(const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vfwscanf(stdin, m, a); va_end(a); return r; }
int swscanf(const wchar_t *s, const wchar_t *m, ...) { va_list a; va_start(a, m); int r = vswscanf(s, m, a); va_end(a); return r; }
size_t wcsftime(wchar_t *d, size_t n, const wchar_t *m, const struct tm *t)
{
    char *e = etroit(m), *x = e && n ? malloc(n) : NULL;
    size_t r = x ? strftime(x, n, e, t) : 0;
    for (size_t i = 0; r && i <= r; i++) d[i] = (unsigned char)x[i];
    free(e); free(x);
    return r;
}
size_t wcslcpy(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcslen(s);
    if (n) { size_t k = l < n ? l : n - 1; wmemcpy(d, s, k); d[k] = 0; }
    return l;
}
size_t wcslcat(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcsnlen(d, n);
    return l == n ? n + wcslen(s) : l + wcslcpy(d + l, s, n - l);
}
/* long, long long et intmax_t ont la meme taille sur cette machine */
long long wcstoll(const wchar_t *s, wchar_t **f, int b) { return wcstol(s, f, b); }
unsigned long long wcstoull(const wchar_t *s, wchar_t **f, int b) { return wcstoul(s, f, b); }
intmax_t wcstoimax(const wchar_t *s, wchar_t **f, int b) { return wcstol(s, f, b); }
uintmax_t wcstoumax(const wchar_t *s, wchar_t **f, int b) { return wcstoul(s, f, b); }
