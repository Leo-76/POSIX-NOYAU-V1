/* poll, readv/writev, libgen, search, glob, ftw, syslog, langinfo, limites de ressources */
#include <libc.h>
#include <poll.h>
#include <sys/uio.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <libgen.h>
#include <search.h>
#include <glob.h>
#include <ftw.h>
#include <syslog.h>
#include <langinfo.h>

#define EN_ERREUR(e) do { errno = (e); return -1; } while (0)

int poll(struct pollfd *v, nfds_t n, int ms)
{
    __point_annulation();
    return syscall(SYS_poll, (long)v, (long)n, ms);
}

/* ---------- entrees-sorties dispersees : un seul appel, donc insecable comme write ---------- */
static ssize_t taille_vecteur(const struct iovec *v, int n)
{
    if (n <= 0 || n > IOV_MAX) EN_ERREUR(EINVAL);
    size_t t = 0;
    for (int i = 0; i < n; i++) {
        if (v[i].iov_len > (size_t)SSIZE_MAX - t) EN_ERREUR(EINVAL);
        t += v[i].iov_len;
    }
    return t;
}
ssize_t writev(int f, const struct iovec *v, int n)
{
    ssize_t t = taille_vecteur(v, n);
    if (t < 0) return -1;
    char *b = malloc(t ? t : 1), *p = b;
    if (!b) EN_ERREUR(ENOMEM);
    for (int i = 0; i < n; i++) memcpy(p, v[i].iov_base, v[i].iov_len), p += v[i].iov_len;
    ssize_t r = write(f, b, t);
    int e = errno; free(b); errno = e;
    return r;
}
ssize_t readv(int f, const struct iovec *v, int n)
{
    ssize_t t = taille_vecteur(v, n);
    if (t < 0) return -1;
    char *b = malloc(t ? t : 1);
    if (!b) EN_ERREUR(ENOMEM);
    ssize_t r = read(f, b, t), reste = r;
    for (int i = 0; i < n && reste > 0; i++) {
        size_t l = (size_t)reste < v[i].iov_len ? (size_t)reste : v[i].iov_len;
        memcpy(v[i].iov_base, b + (r - reste), l); reste -= l;
    }
    int e = errno; free(b); errno = e;
    return r;
}

/* ---------- libgen ---------- */
static char point[] = ".";
char *basename(char *p)
{
    if (!p || !*p) return point;
    size_t n = strlen(p);
    while (n > 1 && p[n - 1] == '/') p[--n] = 0;
    char *b = strrchr(p, '/');
    return b && b[1] ? b + 1 : p;
}
char *dirname(char *p)
{
    if (!p || !*p) return point;
    size_t n = strlen(p);
    while (n > 1 && p[n - 1] == '/') p[--n] = 0;
    char *b = strrchr(p, '/');
    if (!b) return point;
    while (b > p && *b == '/') b--;
    b[1] = 0;
    return p;
}

/* ---------- recherche ---------- */
static ENTRY *table; static size_t places, occupees;
int hcreate(size_t n)
{
    if (table) return 0;
    places = n < 8 ? 11 : n + n / 2 + 1; occupees = 0;
    table = calloc(places, sizeof *table);
    return table != NULL;
}
void hdestroy(void) { free(table); table = NULL; places = occupees = 0; }
ENTRY *hsearch(ENTRY e, ACTION a)
{
    if (!table) return NULL;
    size_t h = 5381;
    for (const char *c = e.key; *c; c++) h = h * 33 + (unsigned char)*c;
    for (size_t i = 0; i < places; i++) {
        ENTRY *x = &table[(h + i) % places];
        if (!x->key) {
            if (a != ENTER) return NULL;
            *x = e; occupees++;
            return x;
        }
        if (!strcmp(x->key, e.key)) return x;
    }
    errno = ENOMEM;
    return NULL;
}
struct maillon { struct maillon *suivant, *precedent; };
void insque(void *element, void *apres)
{
    struct maillon *e = element, *a = apres;
    if (!a) { e->suivant = e->precedent = NULL; return; }
    e->suivant = a->suivant; e->precedent = a;
    if (a->suivant) a->suivant->precedent = e;
    a->suivant = e;
}
void remque(void *element)
{
    struct maillon *e = element;
    if (e->suivant) e->suivant->precedent = e->precedent;
    if (e->precedent) e->precedent->suivant = e->suivant;
}
void *lfind(const void *cle, const void *base, size_t *n, size_t l, int (*f)(const void *, const void *))
{
    const char *p = base;
    for (size_t i = 0; i < *n; i++, p += l) if (!f(cle, p)) return (void *)p;
    return NULL;
}
void *lsearch(const void *cle, void *base, size_t *n, size_t l, int (*f)(const void *, const void *))
{
    void *r = lfind(cle, base, n, l, f);
    if (!r) r = memcpy((char *)base + (*n)++ * l, cle, l);
    return r;
}
/* arbre binaire simple, sans reequilibrage ; le premier champ d'un noeud est la cle */
struct noeud { const void *cle; struct noeud *g, *d; };
void *tsearch(const void *cle, void **racine, int (*f)(const void *, const void *))
{
    if (!racine) return NULL;
    struct noeud **p = (struct noeud **)racine;
    while (*p) {
        int c = f(cle, (*p)->cle);
        if (!c) return *p;
        p = c < 0 ? &(*p)->g : &(*p)->d;
    }
    struct noeud *n = malloc(sizeof *n);
    if (n) *n = (struct noeud){ cle, NULL, NULL }, *p = n;
    return n;
}
void *tfind(const void *cle, void *const *racine, int (*f)(const void *, const void *))
{
    if (!racine) return NULL;
    struct noeud *p = *racine;
    while (p) {
        int c = f(cle, p->cle);
        if (!c) return p;
        p = c < 0 ? p->g : p->d;
    }
    return NULL;
}
void *tdelete(const void *restrict cle, void **restrict racine, int (*f)(const void *, const void *))
{
    if (!racine || !*racine) return NULL;
    struct noeud **p = (struct noeud **)racine, *parent = (struct noeud *)racine;   /* valeur non nulle pour la racine */
    int c;
    while (*p && (c = f(cle, (*p)->cle))) parent = *p, p = c < 0 ? &(*p)->g : &(*p)->d;
    struct noeud *x = *p;
    if (!x) return NULL;
    if (!x->g) *p = x->d;
    else if (!x->d) *p = x->g;
    else {                              /* le plus petit du sous-arbre droit prend sa place */
        struct noeud **m = &x->d;
        while ((*m)->g) m = &(*m)->g;
        struct noeud *s = *m;
        *m = s->d; s->g = x->g; s->d = x->d; *p = s;
    }
    free(x);
    return parent;
}
static void parcours(const struct noeud *n, void (*f)(const void *, VISIT, int), int niveau)
{
    if (!n->g && !n->d) { f(n, leaf, niveau); return; }
    f(n, preorder, niveau);
    if (n->g) parcours(n->g, f, niveau + 1);
    f(n, postorder, niveau);
    if (n->d) parcours(n->d, f, niveau + 1);
    f(n, endorder, niveau);
}
void twalk(const void *racine, void (*f)(const void *, VISIT, int)) { if (racine && f) parcours(racine, f, 0); }

/* ---------- glob ---------- */
static int ajoute_chemin(glob_t *g, const char *c, const char *fin)
{
    size_t dec = g->gl_offs, total = dec + g->gl_pathc + 2;
    if (total > g->__cap) {
        size_t cap = total * 2;
        char **v = realloc(g->gl_pathv, cap * sizeof *v);
        if (!v) return GLOB_NOSPACE;
        g->gl_pathv = v; g->__cap = cap;
    }
    size_t l = strlen(c);
    char *s = malloc(l + strlen(fin) + 1);
    if (!s) return GLOB_NOSPACE;
    strcpy(s, c); strcpy(s + l, fin);
    g->gl_pathv[dec + g->gl_pathc++] = s;
    g->gl_pathv[dec + g->gl_pathc] = NULL;
    return 0;
}
static int magique(const char *s, const char *fin, int echappe)
{
    for (; s < fin; s++) {
        if (echappe && *s == '\\' && s + 1 < fin) { s++; continue; }
        if (*s == '*' || *s == '?' || *s == '[') return 1;
    }
    return 0;
}
/* chemin[0..n[ est deja developpe ; motif commence a une composante */
static int developpe(char *chemin, size_t n, const char *motif, int drapeaux, int (*erreur)(const char *, int), glob_t *g)
{
    while (*motif == '/') { if (n >= PATH_MAX - 1) return 0; chemin[n++] = *motif++; }
    chemin[n] = 0;
    struct stat st;
    if (!*motif) {
        if (lstat(chemin, &st)) return 0;
        if (S_ISLNK(st.st_mode) && stat(chemin, &st)) st.st_mode = S_IFLNK;
        return ajoute_chemin(g, chemin, (drapeaux & GLOB_MARK) && S_ISDIR(st.st_mode) && chemin[n - 1] != '/' ? "/" : "");
    }
    const char *fin = motif; while (*fin && *fin != '/') fin++;
    size_t l = fin - motif;
    char m[PATH_MAX];
    if (l >= sizeof m) return 0;
    memcpy(m, motif, l); m[l] = 0;
    if (!magique(motif, fin, !(drapeaux & GLOB_NOESCAPE))) {
        for (const char *p = m; *p; p++) {
            if (*p == '\\' && p[1] && !(drapeaux & GLOB_NOESCAPE)) p++;
            if (n >= PATH_MAX - 1) return 0;
            chemin[n++] = *p;
        }
        return developpe(chemin, n, fin, drapeaux, erreur, g);
    }
    DIR *d = opendir(n ? chemin : ".");
    if (!d) {
        int e = errno;
        if (e == ENOTDIR || e == ENOENT) return 0;
        return (erreur && erreur(n ? chemin : ".", e)) || (drapeaux & GLOB_ERR) ? GLOB_ABORTED : 0;
    }
    /* les noms sont releves avant de descendre : un seul descripteur ouvert a la fois */
    char **noms = NULL; size_t nb = 0, cap = 0; int r = 0;
    for (struct dirent *e; (e = readdir(d));) {
        if (fnmatch(m, e->d_name, FNM_PERIOD | (drapeaux & GLOB_NOESCAPE ? FNM_NOESCAPE : 0))) continue;
        if (nb == cap) {
            char **v = realloc(noms, (cap = cap * 2 + 16) * sizeof *v);
            if (!v) { r = GLOB_NOSPACE; break; }
            noms = v;
        }
        if (!(noms[nb] = strdup(e->d_name))) { r = GLOB_NOSPACE; break; }
        nb++;
    }
    closedir(d);
    for (size_t i = 0; i < nb; i++) {
        size_t k = strlen(noms[i]);
        if (!r && n + k < PATH_MAX - 1) {
            memcpy(chemin + n, noms[i], k); chemin[n + k] = 0;
            r = developpe(chemin, n + k, fin, drapeaux, erreur, g);
        }
        free(noms[i]);
    }
    free(noms);
    return r;
}
static int par_nom(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
int glob(const char *motif, int drapeaux, int (*erreur)(const char *, int), glob_t *g)
{
    if (!(drapeaux & GLOB_APPEND)) { g->gl_pathc = 0; g->gl_pathv = NULL; g->__cap = 0; if (!(drapeaux & GLOB_DOOFFS)) g->gl_offs = 0; }
    if (!g->gl_pathv) {
        g->__cap = g->gl_offs + 16;
        if (!(g->gl_pathv = calloc(g->__cap, sizeof *g->gl_pathv))) return GLOB_NOSPACE;
    }
    size_t avant = g->gl_pathc;
    char chemin[PATH_MAX];
    int r = *motif ? developpe(chemin, 0, motif, drapeaux, erreur, g) : 0;
    if (r) return r;
    if (g->gl_pathc == avant) return drapeaux & GLOB_NOCHECK ? ajoute_chemin(g, motif, "") : GLOB_NOMATCH;
    if (!(drapeaux & GLOB_NOSORT)) qsort(g->gl_pathv + g->gl_offs + avant, g->gl_pathc - avant, sizeof(char *), par_nom);
    return 0;
}
void globfree(glob_t *g)
{
    if (g->gl_pathv) for (size_t i = 0; i < g->gl_pathc; i++) free(g->gl_pathv[g->gl_offs + i]);
    free(g->gl_pathv); g->gl_pathv = NULL; g->gl_pathc = 0; g->__cap = 0;
}

/* ---------- ftw et nftw ---------- */
struct marche {
    int (*f3)(const char *, const struct stat *, int);
    int (*f4)(const char *, const struct stat *, int, struct FTW *);
    int drapeaux; u64 peripherique; char chemin[PATH_MAX];
    struct { u64 dev, ino; } pile[64];      /* ancetres, contre les boucles de liens */
};
static int appelle(struct marche *m, const struct stat *st, int genre, int base, int niveau)
{
    if (m->f3) return m->f3(m->chemin, st, genre);
    struct FTW w = { base, niveau };
    char ici[PATH_MAX]; int revenir = 0;
    if (m->drapeaux & FTW_CHDIR) {          /* se placer dans le repertoire qui contient l'objet */
        if (!getcwd(ici, sizeof ici)) return -1;
        if (base > 0) {
            char parent[PATH_MAX];
            memcpy(parent, m->chemin, base); parent[base > 1 ? base - 1 : base] = 0;
            if (chdir(parent)) return -1;
            revenir = 1;
        }
    }
    int r = m->f4(m->chemin, st, genre, &w);
    if (revenir && chdir(ici)) return -1;
    return r;
}
static int visite(struct marche *m, size_t n, int base, int niveau)
{
    struct stat st;
    int phys = m->drapeaux & FTW_PHYS;
    if (phys ? lstat(m->chemin, &st) : stat(m->chemin, &st)) {
        if (!phys && !lstat(m->chemin, &st) && S_ISLNK(st.st_mode)) return appelle(m, &st, m->f3 ? FTW_NS : FTW_SLN, base, niveau);
        if (errno == EACCES && niveau) { memset(&st, 0, sizeof st); return appelle(m, &st, FTW_NS, base, niveau); }
        return -1;
    }
    if (!niveau) m->peripherique = st.st_dev;
    else if ((m->drapeaux & FTW_MOUNT) && st.st_dev != m->peripherique) return 0;
    if (S_ISLNK(st.st_mode)) return appelle(m, &st, FTW_SL, base, niveau);
    if (!S_ISDIR(st.st_mode)) return appelle(m, &st, FTW_F, base, niveau);
    for (int i = 0; i < niveau && i < 64; i++)
        if (m->pile[i].dev == st.st_dev && m->pile[i].ino == st.st_ino) return 0;
    if (niveau < 64) m->pile[niveau].dev = st.st_dev, m->pile[niveau].ino = st.st_ino;
    DIR *d = opendir(m->chemin);
    if (!d) return errno == EACCES ? appelle(m, &st, FTW_DNR, base, niveau) : -1;
    char **noms = NULL; size_t nb = 0, cap = 0; int r = 0;
    for (struct dirent *e; (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (nb == cap) {
            char **v = realloc(noms, (cap = cap * 2 + 16) * sizeof *v);
            if (!v) { r = -1; break; }
            noms = v;
        }
        if (!(noms[nb] = strdup(e->d_name))) { r = -1; break; }
        nb++;
    }
    closedir(d);
    if (!r && !(m->drapeaux & FTW_DEPTH)) r = appelle(m, &st, FTW_D, base, niveau);
    for (size_t i = 0; i < nb; i++) {
        size_t k = strlen(noms[i]), s = n && m->chemin[n - 1] != '/';
        if (!r) {
            if (n + s + k >= PATH_MAX) { errno = ENAMETOOLONG; r = -1; }
            else {
                m->chemin[n] = '/';
                memcpy(m->chemin + n + s, noms[i], k + 1);
                r = visite(m, n + s + k, n + s, niveau + 1);
                m->chemin[n] = 0;
            }
        }
        free(noms[i]);
    }
    free(noms);
    if (!r && (m->drapeaux & FTW_DEPTH)) r = appelle(m, &st, FTW_DP, base, niveau);
    return r;
}
static int marche(struct marche *m, const char *depart)
{
    size_t n = strlen(depart);
    if (!n) EN_ERREUR(ENOENT);
    if (n >= PATH_MAX) EN_ERREUR(ENAMETOOLONG);
    memcpy(m->chemin, depart, n + 1);
    while (n > 1 && m->chemin[n - 1] == '/') m->chemin[--n] = 0;
    char *b = strrchr(m->chemin, '/');
    return visite(m, n, b && b[1] ? b + 1 - m->chemin : 0, 0);
}
int ftw(const char *depart, int (*f)(const char *, const struct stat *, int), int fds)
{
    struct marche m = { .f3 = f };
    return marche(&m, depart);
}
int nftw(const char *depart, int (*f)(const char *, const struct stat *, int, struct FTW *), int fds, int drapeaux)
{
    struct marche m = { .f4 = f, .drapeaux = drapeaux };
    return marche(&m, depart);
}

/* ---------- journal : une ligne par message dans /var/log/messages, sinon sur la console ---------- */
static const char *nom_journal; static int options_journal, origine = LOG_USER, masque = 0xff;
void openlog(const char *nom, int options, int f) { nom_journal = nom; options_journal = options; if (f) origine = f; }
void closelog(void) { nom_journal = NULL; options_journal = 0; origine = LOG_USER; }
int setlogmask(int m) { int ancien = masque; if (m) masque = m; return ancien; }
void syslog(int priorite, const char *format, ...)
{
    int err = errno;
    if (!(masque & LOG_MASK(priorite & 7))) return;
    char f[256], l[512]; size_t k = 0;
    for (const char *p = format; *p && k < sizeof f - 64; p++) {      /* %m : message de errno */
        if (*p == '%' && p[1] == 'm') {
            for (const char *s = strerror(err); *s && k < sizeof f - 2; s++) { if (*s == '%') f[k++] = '%'; f[k++] = *s; }
            p++;
        } else { f[k++] = *p; if (*p == '%' && p[1]) f[k++] = *++p; }
    }
    f[k] = 0;
    time_t t = time(0);
    int n = strftime(l, 64, "%b %e %H:%M:%S ", localtime(&t));
    n += snprintf(l + n, sizeof l - n, "%.64s", nom_journal ? nom_journal : "journal");   /* nom borne : l reste assez grand */
    if (options_journal & LOG_PID) n += snprintf(l + n, sizeof l - n, "[%d]", (int)getpid());
    n += snprintf(l + n, sizeof l - n, ": ");
    va_list a; va_start(a, format); n += vsnprintf(l + n, sizeof l - n - 1, f, a); va_end(a);
    if (n > (int)sizeof l - 2) n = sizeof l - 2;
    l[n++] = '\n';
    int d = open("/var/log/messages", O_WRONLY | O_APPEND);
    if (d < 0 && (options_journal & LOG_CONS)) d = open("/dev/console", O_WRONLY);
    if (d >= 0) { write(d, l, n); close(d); }
    errno = err;
}

/* ---------- langinfo : locale C ---------- */
char *nl_langinfo(nl_item i)
{
    static char *const v[] = {
        [CODESET] = "ANSI_X3.4-1968", [D_T_FMT] = "%a %b %e %H:%M:%S %Y", [D_FMT] = "%m/%d/%y", [T_FMT] = "%H:%M:%S",
        [T_FMT_AMPM] = "%I:%M:%S %p", [AM_STR] = "AM", [PM_STR] = "PM",
        [DAY_1] = "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
        [ABDAY_1] = "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat",
        [MON_1] = "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December",
        [ABMON_1] = "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
        [RADIXCHAR] = ".", [YESEXPR] = "^[yY]", [NOEXPR] = "^[nN]" };
    return (unsigned)i < sizeof v / sizeof *v && v[i] ? v[i] : "";
}

/* ---------- ressources : les limites sont celles, fixes, du noyau ---------- */
int getrlimit(int r, struct rlimit *l)
{
    rlim_t v;
    switch (r) {
    case RLIMIT_CORE: v = 0; break;                                  /* aucun fichier core */
    case RLIMIT_CPU: case RLIMIT_DATA: case RLIMIT_AS: v = RLIM_INFINITY; break;
    case RLIMIT_FSIZE: {
        struct noyau_limite n;
        if (syscall(SYS_getrlimit, (long)&n, 0, 0)) return -1;
        l->rlim_cur = n.cur; l->rlim_max = n.max;
        return 0;
    }
    case RLIMIT_NOFILE: v = OPEN_MAX; break;
    case RLIMIT_STACK: v = 128 * 1024; break;
    default: EN_ERREUR(EINVAL);
    }
    l->rlim_cur = l->rlim_max = v;
    return 0;
}
int setrlimit(int r, const struct rlimit *l)
{
    struct rlimit a;
    if (getrlimit(r, &a)) return -1;
    if (l->rlim_cur > l->rlim_max) EN_ERREUR(EINVAL);
    if (r == RLIMIT_FSIZE) {
        struct noyau_limite n = { l->rlim_cur, l->rlim_max };
        return syscall(SYS_setrlimit, (long)&n, 0, 0);
    }
    if (l->rlim_cur == a.rlim_cur && l->rlim_max == a.rlim_max) return 0;
    EN_ERREUR(EPERM);                   /* le noyau ne sait pas changer une limite : on ne fait pas semblant */
}
int getrusage(int qui, struct rusage *u)
{
    struct tms t;
    if (qui != RUSAGE_SELF && qui != RUSAGE_CHILDREN) EN_ERREUR(EINVAL);
    times(&t);
    clock_t a = qui ? t.tms_cutime : t.tms_utime, s = qui ? t.tms_cstime : t.tms_stime;
    u->ru_utime = (struct timeval){ a / CLK_TCK, a % CLK_TCK * (1000000 / CLK_TCK) };
    u->ru_stime = (struct timeval){ s / CLK_TCK, s % CLK_TCK * (1000000 / CLK_TCK) };
    return 0;
}

/* ---------- priorites et systemes de fichiers ---------- */
int getpriority(int genre, id_t qui)
{
    int r = syscall(SYS_getpriority, genre, qui, 0);
    return r < 0 ? -1 : (errno = 0, r - NZERO);       /* -1 est aussi une valeur : errno la distingue */
}
int setpriority(int genre, id_t qui, int v) { return syscall(SYS_setpriority, genre, qui, v); }
int nice(int n)
{
    errno = 0;
    int v = getpriority(PRIO_PROCESS, 0);
    if (errno) return -1;
    if (setpriority(PRIO_PROCESS, 0, v + n)) { if (errno == EACCES) errno = EPERM; return -1; }
    return getpriority(PRIO_PROCESS, 0);
}
int statvfs(const char *c, struct statvfs *s) { return syscall(SYS_statvfs, (long)c, (long)s, 0); }
int fstatvfs(int fd, struct statvfs *s)
{
    struct stat st;
    if (fstat(fd, &st)) return -1;
    return statvfs(st.st_dev == 2 ? "/disque" : "/", s);     /* deux systemes seulement : memoire et disque */
}
