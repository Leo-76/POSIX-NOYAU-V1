/* caracteres larges (locale C), catalogues de messages, fmtmsg, ulimit */
#include <libc.h>
#include <wchar.h>
#include <nl_types.h>
#include <fmtmsg.h>
#include <ulimit.h>
#include <sys/resource.h>

/* ---------- classes : locale C, rien au-dela de 127 ---------- */
static int haut(wint_t c) { return c >= 'A' && c <= 'Z'; }
static int bas(wint_t c) { return c >= 'a' && c <= 'z'; }
int iswupper(wint_t c) { return haut(c); }
int iswlower(wint_t c) { return bas(c); }
int iswalpha(wint_t c) { return haut(c) || bas(c); }
int iswdigit(wint_t c) { return c >= '0' && c <= '9'; }
int iswalnum(wint_t c) { return iswalpha(c) || iswdigit(c); }
int iswxdigit(wint_t c) { return iswdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int iswblank(wint_t c) { return c == ' ' || c == '\t'; }
int iswspace(wint_t c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
int iswcntrl(wint_t c) { return c < 32 || c == 127; }
int iswprint(wint_t c) { return c >= 32 && c < 127; }
int iswgraph(wint_t c) { return c > 32 && c < 127; }
int iswpunct(wint_t c) { return iswgraph(c) && !iswalnum(c); }
wint_t towlower(wint_t c) { return haut(c) ? c + 32 : c; }
wint_t towupper(wint_t c) { return bas(c) ? c - 32 : c; }
static int (*const classes[])(wint_t) = { iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph, iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit };
wctype_t wctype(const char *n)
{
    static const char *const noms[] = { "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit" };
    for (int i = 0; i < 12; i++) if (!strcmp(n, noms[i])) return i + 1;
    return 0;
}
int iswctype(wint_t c, wctype_t t) { return t >= 1 && t <= 12 ? classes[t - 1](c) : 0; }
wctrans_t wctrans(const char *n) { return !strcmp(n, "tolower") ? 1 : !strcmp(n, "toupper") ? 2 : 0; }
wint_t towctrans(wint_t c, wctrans_t t) { return t == 1 ? towlower(c) : t == 2 ? towupper(c) : c; }

/* ---------- conversions : un octet par caractere ---------- */
wint_t btowc(int c) { return c == EOF ? WEOF : (wint_t)(unsigned char)c; }
int wctob(wint_t c) { return c <= 255 ? (int)c : EOF; }
int mbsinit(const mbstate_t *e) { (void)e; return 1; }
size_t mbrtowc(wchar_t *w, const char *s, size_t n, mbstate_t *e)
{
    (void)e;
    if (!s) return 0;
    if (!n) return (size_t)-2;
    if (w) *w = (unsigned char)*s;
    return *s != 0;
}
size_t mbrlen(const char *s, size_t n, mbstate_t *e) { return mbrtowc(NULL, s, n, e); }
size_t wcrtomb(char *s, wchar_t w, mbstate_t *e)
{
    (void)e;
    if (!s) return 1;
    if ((unsigned)w > 255) { errno = EILSEQ; return (size_t)-1; }
    *s = (char)w;
    return 1;
}
size_t mbsrtowcs(wchar_t *d, const char **s, size_t n, mbstate_t *e)
{
    (void)e;
    size_t i = 0;
    if (!d) return strlen(*s);
    for (; i < n; i++) {
        d[i] = (unsigned char)(*s)[i];
        if (!d[i]) { *s = NULL; return i; }
    }
    *s += i;
    return i;
}
size_t wcsrtombs(char *d, const wchar_t **s, size_t n, mbstate_t *e)
{
    (void)e;
    const wchar_t *w = *s;
    for (size_t i = 0; !d || i < n; i++) {
        if ((unsigned)w[i] > 255) { if (d) *s = w + i; errno = EILSEQ; return (size_t)-1; }
        if (d) d[i] = (char)w[i];
        if (!w[i]) { if (d) *s = NULL; return i; }
    }
    *s = w + n;
    return n;
}

/* ---------- chaines larges ---------- */
size_t wcslen(const wchar_t *s) { size_t n = 0; while (s[n]) n++; return n; }
size_t wcsnlen(const wchar_t *s, size_t m) { size_t n = 0; while (n < m && s[n]) n++; return n; }
wchar_t *wmemcpy(wchar_t *d, const wchar_t *s, size_t n) { return memcpy(d, s, n * sizeof *d); }
wchar_t *wmemmove(wchar_t *d, const wchar_t *s, size_t n) { return memmove(d, s, n * sizeof *d); }
wchar_t *wmemset(wchar_t *d, wchar_t c, size_t n) { for (size_t i = 0; i < n; i++) d[i] = c; return d; }
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) { for (size_t i = 0; i < n; i++) if (s[i] == c) return (wchar_t *)s + i; return NULL; }
int wmemcmp(const wchar_t *a, const wchar_t *b, size_t n) { for (size_t i = 0; i < n; i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1; return 0; }
int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        if (!a[i]) break;
    }
    return 0;
}
int wcscmp(const wchar_t *a, const wchar_t *b) { return wcsncmp(a, b, (size_t)-1); }
int wcscoll(const wchar_t *a, const wchar_t *b) { return wcscmp(a, b); }
size_t wcsxfrm(wchar_t *d, const wchar_t *s, size_t n) { size_t l = wcslen(s); if (l < n) wmemcpy(d, s, l + 1); return l; }
wchar_t *wcscpy(wchar_t *d, const wchar_t *s) { return wmemcpy(d, s, wcslen(s) + 1); }
wchar_t *wcsncpy(wchar_t *d, const wchar_t *s, size_t n)
{
    size_t l = wcsnlen(s, n);
    wmemcpy(d, s, l); wmemset(d + l, 0, n - l);
    return d;
}
wchar_t *wcscat(wchar_t *d, const wchar_t *s) { wcscpy(d + wcslen(d), s); return d; }
wchar_t *wcsncat(wchar_t *d, const wchar_t *s, size_t n)
{
    wchar_t *f = d + wcslen(d); size_t l = wcsnlen(s, n);
    wmemcpy(f, s, l); f[l] = 0;
    return d;
}
wchar_t *wcschr(const wchar_t *s, wchar_t c) { return wmemchr(s, c, wcslen(s) + 1); }
wchar_t *wcsrchr(const wchar_t *s, wchar_t c) { for (size_t i = wcslen(s) + 1; i--;) if (s[i] == c) return (wchar_t *)s + i; return NULL; }
size_t wcsspn(const wchar_t *s, const wchar_t *e) { size_t n = 0; while (s[n] && wcschr(e, s[n])) n++; return n; }
size_t wcscspn(const wchar_t *s, const wchar_t *e) { size_t n = 0; while (s[n] && !wcschr(e, s[n])) n++; return n; }
wchar_t *wcspbrk(const wchar_t *s, const wchar_t *e) { s += wcscspn(s, e); return *s ? (wchar_t *)s : NULL; }
wchar_t *wcsstr(const wchar_t *s, const wchar_t *m)
{
    size_t l = wcslen(m);
    for (;; s++) { if (!wcsncmp(s, m, l)) return (wchar_t *)s; if (!*s) return NULL; }
}
wchar_t *wcsdup(const wchar_t *s) { size_t n = wcslen(s) + 1; wchar_t *d = malloc(n * sizeof *d); return d ? wmemcpy(d, s, n) : NULL; }
wchar_t *wcstok(wchar_t *s, const wchar_t *sep, wchar_t **reste)
{
    if (!s && !(s = *reste)) return NULL;
    s += wcsspn(s, sep);
    if (!*s) return *reste = NULL;
    wchar_t *f = s + wcscspn(s, sep);
    if (*f) *f++ = 0; else f = NULL;
    *reste = f;
    return s;
}
int wcwidth(wchar_t c) { return !c ? 0 : iswprint(c) ? 1 : -1; }
int wcswidth(const wchar_t *s, size_t n)
{
    int l = 0;
    for (size_t i = 0; i < n && s[i]; i++) { if (wcwidth(s[i]) < 0) return -1; l++; }
    return l;
}
/* un nombre ne contient que des caracteres d'un octet : on convertit le debut et on reporte la position */
static size_t etroit(char *d, size_t cap, const wchar_t *s)
{
    size_t n = 0;
    while (n < cap - 1 && s[n] && (unsigned)s[n] < 128) d[n] = (char)s[n], n++;
    d[n] = 0;
    return n;
}
static unsigned long en_nombre(const wchar_t *s, wchar_t **fin, int base, int signe)
{
    size_t saut = 0; while (iswspace(s[saut])) saut++;
    char t[128], *f; etroit(t, sizeof t, s + saut);
    unsigned long v = signe ? (unsigned long)strtol(t, &f, base) : strtoul(t, &f, base);
    if (fin) *fin = (wchar_t *)(f == t ? s : s + saut + (f - t));
    return v;
}
long wcstol(const wchar_t *s, wchar_t **fin, int base) { return (long)en_nombre(s, fin, base, 1); }
unsigned long wcstoul(const wchar_t *s, wchar_t **fin, int base) { return en_nombre(s, fin, base, 0); }

/* ---------- catalogues : aucun ---------- */
nl_catd catopen(const char *n, int f) { (void)n; (void)f; errno = ENOENT; return (nl_catd)-1; }
char *catgets(nl_catd c, int ens, int num, const char *defaut) { (void)c; (void)ens; (void)num; errno = EBADF; return (char *)defaut; }
int catclose(nl_catd c) { (void)c; errno = EBADF; return -1; }

/* ---------- fmtmsg ---------- */
static int ecrit_message(int fd, const char *etiquette, int gravite, const char *texte, const char *action, const char *repere)
{
    static const char *const g[] = { "", "HALT", "ERROR", "WARNING", "INFO" };
    char l[512];
    int n = snprintf(l, sizeof l, "%s%s%s%s%s%s%s%s%s%s%s\n",
        etiquette ? etiquette : "", etiquette ? ": " : "", g[gravite], gravite ? ": " : "", texte ? texte : "",
        action || repere ? "\n" : "", action ? "TO FIX: " : "", action ? action : "", action && repere ? "  " : "", repere ? repere : "", "");
    if (n > (int)sizeof l - 1) n = sizeof l - 1, l[n - 1] = '\n';
    return write(fd, l, n) == n;
}
int fmtmsg(long classe, const char *etiquette, int gravite, const char *texte, const char *action, const char *repere)
{
    if (gravite < MM_NOSEV || gravite > MM_INFO) return MM_NOTOK;
    int demandes = 0, rates = 0, r = 0;
    if (classe & MM_PRINT) { demandes++; if (!ecrit_message(2, etiquette, gravite, texte, action, repere)) rates++, r |= MM_NOMSG; }
    if (classe & MM_CONSOLE) {
        demandes++;
        int f = open("/dev/console", O_WRONLY);
        if (f < 0 || !ecrit_message(f, etiquette, gravite, texte, action, repere)) rates++, r |= MM_NOCON;
        if (f >= 0) close(f);
    }
    return rates && rates == demandes ? MM_NOTOK : r;
}

/* ---------- ulimit : la limite de taille de fichier, en blocs de 512 octets ---------- */
long ulimit(int cmd, ...)
{
    struct rlimit l;
    if (cmd == UL_GETFSIZE) return getrlimit(RLIMIT_FSIZE, &l) ? -1 : (long)(l.rlim_cur / 512);
    if (cmd != UL_SETFSIZE) { errno = EINVAL; return -1; }
    va_list a; va_start(a, cmd); long v = va_arg(a, long); va_end(a);
    l.rlim_cur = l.rlim_max = (rlim_t)v * 512;
    return setrlimit(RLIMIT_FSIZE, &l) ? -1 : v;
}

/* ---------- realpath : chemin absolu sans ., .. ni lien symbolique ---------- */
char *realpath(const char *restrict chemin, char *restrict res)
{
    char reste[PATH_MAX], r[PATH_MAX], but[PATH_MAX];
    int liens = 0;
    if (!chemin) { errno = EINVAL; return NULL; }
    if (!*chemin) { errno = ENOENT; return NULL; }
    if (strlen(chemin) >= PATH_MAX) { errno = ENAMETOOLONG; return NULL; }
    strcpy(reste, chemin);
    if (*reste == '/') strcpy(r, "/");
    else if (!getcwd(r, sizeof r)) return NULL;
    for (char *p = reste; *p;) {
        while (*p == '/') p++;
        if (!*p) break;
        size_t n = strcspn(p, "/"), l = strlen(r);
        int encore = p[n] == '/';
        if (n == 1 && *p == '.') { p += n; continue; }
        if (n == 2 && p[0] == '.' && p[1] == '.') {
            char *b = strrchr(r, '/');
            b[b == r] = 0;
            p += n; continue;
        }
        if (l + n + 2 > PATH_MAX) { errno = ENAMETOOLONG; return NULL; }
        if (l > 1) r[l++] = '/';
        memcpy(r + l, p, n); r[l + n] = 0;
        p += n;
        struct stat s;
        if (lstat(r, &s)) return NULL;
        if (S_ISLNK(s.st_mode)) {
            if (++liens > SYMLOOP_MAX) { errno = ELOOP; return NULL; }
            ssize_t k = readlink(r, but, sizeof but - 1);
            if (k < 0) return NULL;
            if (k + strlen(p) + 1 > PATH_MAX) { errno = ENAMETOOLONG; return NULL; }
            memcpy(but + k, p, strlen(p) + 1);
            strcpy(reste, but); p = reste;
            if (*reste == '/') strcpy(r, "/");
            else { char *b = strrchr(r, '/'); b[b == r] = 0; }
        } else if (encore && !S_ISDIR(s.st_mode)) { errno = ENOTDIR; return NULL; }
    }
    if (!res && !(res = malloc(strlen(r) + 1))) return NULL;
    return strcpy(res, r);
}

char *strndup(const char *s, size_t n)
{
    size_t l = 0; while (l < n && s[l]) l++;
    char *d = malloc(l + 1);
    if (d) memcpy(d, s, l), d[l] = 0;
    return d;
}
