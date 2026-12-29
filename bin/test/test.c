/* test expression, [ expression ] : la commande externe (env, find -exec, xargs) ; le shell a la
   sienne. Code 0 si vrai, 1 si faux, 2 si l'expression est mal formee. */
#include <libc.h>

static char **a;
static int n, i, faute;

static int expression(void);

static int entier(const char *s, long *v)
{
    char *f;
    *v = strtol(s, &f, 10);
    while (*f == ' ' || *f == '\t') f++;
    if (f == s || *f) faute = 1;
    return !faute;
}

static int binaire(const char *o)
{
    static const char *const ops[] = { "=", "!=", "<", ">", "-eq", "-ne", "-lt", "-le", "-gt", "-ge", "-nt", "-ot", "-ef" };
    for (int k = 0; k < 13; k++) if (!strcmp(o, ops[k])) return k;
    return -1;
}

static int compare(const char *x, int op, const char *y)
{
    struct stat s, t;
    long p, q;
    if (op == 0) return !strcmp(x, y);
    if (op == 1) return strcmp(x, y) != 0;
    if (op == 2) return strcmp(x, y) < 0;
    if (op == 3) return strcmp(x, y) > 0;
    if (op >= 10) {
        int ex = !stat(x, &s), ey = !stat(y, &t);
        if (op == 12) return ex && ey && s.st_ino == t.st_ino && s.st_dev == t.st_dev;
        if (op == 10) return ex && (!ey || s.st_mtime > t.st_mtime);
        return ey && (!ex || s.st_mtime < t.st_mtime);
    }
    if (!entier(x, &p) || !entier(y, &q)) return 0;
    return op == 4 ? p == q : op == 5 ? p != q : op == 6 ? p < q : op == 7 ? p <= q : op == 8 ? p > q : p >= q;
}

static int unaire(int o, const char *y)
{
    struct stat s;
    long v;
    switch (o) {
    case 'n': return *y != 0;
    case 'z': return !*y;
    case 't': return entier(y, &v) && isatty((int)v);
    case 'r': return !access(y, R_OK);
    case 'w': return !access(y, W_OK);
    case 'x': return !access(y, X_OK);
    case 'h': case 'L': return !lstat(y, &s) && S_ISLNK(s.st_mode);
    }
    if (stat(y, &s)) return 0;
    switch (o) {
    case 'e': return 1;
    case 'f': return S_ISREG(s.st_mode);
    case 'd': return S_ISDIR(s.st_mode);
    case 'c': return S_ISCHR(s.st_mode);
    case 'b': return S_ISBLK(s.st_mode);
    case 'p': return S_ISFIFO(s.st_mode);
    case 'S': return S_ISSOCK(s.st_mode);
    case 's': return s.st_size > 0;
    case 'u': return (s.st_mode & S_ISUID) != 0;
    case 'g': return (s.st_mode & S_ISGID) != 0;
    case 'k': return (s.st_mode & S_ISVTX) != 0;
    case 'O': return s.st_uid == geteuid();
    case 'G': return s.st_gid == getegid();
    }
    return 0;
}

static int primaire(void)
{
    if (i >= n) { faute = 1; return 0; }
    const char *x = a[i];
    /* une comparaison passe avant : "test ! = x" compare deux mots */
    if (i + 2 < n && binaire(a[i + 1]) >= 0) {
        int op = binaire(a[i + 1]);
        const char *y = a[i + 2];
        i += 3;
        return compare(x, op, y);
    }
    if (!strcmp(x, "!") && i + 1 < n) { i++; return !primaire(); }
    if (!strcmp(x, "(") && i + 1 < n) {
        i++;
        int r = expression();
        if (i < n && !strcmp(a[i], ")")) i++; else faute = 1;
        return r;
    }
    if (x[0] == '-' && x[1] && !x[2] && i + 1 < n && strchr("nztrwxhLefdcbpSsugkOG", x[1])) {
        i += 2;
        return unaire(x[1], a[i - 1]);
    }
    i++;
    return *x != 0;
}

static int et(void)
{
    int r = primaire();
    while (i < n && !strcmp(a[i], "-a")) { i++; int d = primaire(); r = r && d; }
    return r;
}

static int expression(void)
{
    int r = et();
    while (i < n && !strcmp(a[i], "-o")) { i++; int d = et(); r = r || d; }
    return r;
}

int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "[")) {
        if (ac < 2 || strcmp(av[ac - 1], "]")) { dprintf(2, "[: ] manquant\n"); return 2; }
        ac--;
    }
    a = av + 1;
    n = ac - 1;
    if (!n) return 1;
    if (n == 1) return !*a[0];
    int r = expression();
    if (faute || i != n) { dprintf(2, "%s: expression mal formee\n", nom); return 2; }
    return !r;
}
