/* diff : differences entre fichiers et dossiers (formats normal, -c, -C, -u, -U, -e, -f ; -b, -r) */
struct fich { char **v; int n, sans_fin; long *h; char *donnees; int binaire; time_t date; };
static int d_format, d_contexte, d_b, d_r;      /* format : 0 normal, 'c', 'u', 'e', 'f' */
static char d_options[64];

/* la ligne telle qu'elle est comparee : avec -b, les suites de blancs valent un espace et ceux de la fin ne comptent pas */
static int d_suivant(const char **p)
{
    const char *s = *p;
    if (d_b && (*s == ' ' || *s == '\t')) {
        while (*s == ' ' || *s == '\t') s++;
        *p = s;
        return *s ? ' ' : 0;
    }
    if (*s) *p = s + 1;
    return (unsigned char)*s;
}
static int d_egal(const struct fich *a, int i, const struct fich *b, int j)
{
    if (a->h[i] != b->h[j]) return 0;
    if (!d_b && (a->sans_fin && i == a->n - 1) != (b->sans_fin && j == b->n - 1)) return 0;
    const char *x = a->v[i], *y = b->v[j];
    for (;;) {
        int c = d_suivant(&x), e = d_suivant(&y);
        if (c != e) return 0;
        if (!c) return 1;
    }
}
static int d_lit(const char *nom, struct fich *f)
{
    memset(f, 0, sizeof *f);
    int std = !strcmp(nom, "-"), fd = std ? 0 : open(nom, O_RDONLY);
    if (fd < 0) { echec(nom); return -1; }
    struct stat st;
    if (!fstat(fd, &st)) f->date = st.st_mtime;
    size_t n = 0, cap = 4096;
    char *t = malloc(cap);
    ssize_t k = 0;
    while (t && (k = read(fd, t + n, cap - n - 1)) > 0) if ((n += k) + 1 >= cap) t = realloc(t, cap *= 2);
    if (!std) close(fd);
    if (!t || k < 0) { echec(nom); return -1; }
    t[n] = 0;
    f->donnees = t;
    f->binaire = memchr(t, 0, n) != NULL;
    if (f->binaire) { f->n = n; return 0; }
    int c = 0;
    for (size_t i = 0; i < n; i++) c += t[i] == '\n';
    if (n && t[n - 1] != '\n') { c++; f->sans_fin = 1; }
    f->v = malloc((c + 1) * sizeof *f->v); f->h = malloc((c + 1) * sizeof *f->h);
    if (!f->v || !f->h) { echec(nom); return -1; }
    for (char *s = t; s < t + n; ) {
        char *e = memchr(s, '\n', t + n - s);
        if (e) *e = 0;
        unsigned long h = 5381;
        const char *p = s;
        for (int x; (x = d_suivant(&p)); ) h = h * 33 + x;
        f->v[f->n] = s; f->h[f->n++] = h;
        s = e ? e + 1 : t + n;
    }
    return 0;
}
static void d_libere(struct fich *f) { free(f->v); free(f->h); free(f->donnees); }

/* Myers, en place lineaire : marque les lignes supprimees de a et ajoutees dans b */
static char *d_ota, *d_mis;
static int *d_av, *d_ar;
static const struct fich *d_fa, *d_fb;
static void d_compare(int a0, int a1, int b0, int b1)
{
    while (a0 < a1 && b0 < b1 && d_egal(d_fa, a0, d_fb, b0)) a0++, b0++;
    while (a0 < a1 && b0 < b1 && d_egal(d_fa, a1 - 1, d_fb, b1 - 1)) a1--, b1--;
    if (a0 == a1) { while (b0 < b1) d_mis[b0++] = 1; return; }
    if (b0 == b1) { while (a0 < a1) d_ota[a0++] = 1; return; }
    int n = a1 - a0, m = b1 - b0, delta = n - m, impair = delta & 1, max = (n + m + 1) / 2;
    int *v = d_av, *w = d_ar;               /* indexes par la diagonale, centres */
    v[1] = 0; w[1] = 0;
    for (int d = 0; d <= max; d++) {
        for (int k = -d; k <= d; k += 2) {
            int x = k == -d || (k != d && v[k - 1] < v[k + 1]) ? v[k + 1] : v[k - 1] + 1, y = x - k, x0 = x, y0 = y;
            while (x < n && y < m && d_egal(d_fa, a0 + x, d_fb, b0 + y)) x++, y++;
            v[k] = x;
            if (impair && k >= delta - (d - 1) && k <= delta + (d - 1) && x + w[delta - k] >= n) {
                d_compare(a0, a0 + x0, b0, b0 + y0);
                d_compare(a0 + x, a1, b0 + y, b1);
                return;
            }
        }
        for (int k = -d; k <= d; k += 2) {
            int x = k == -d || (k != d && w[k - 1] < w[k + 1]) ? w[k + 1] : w[k - 1] + 1, y = x - k, x0 = x, y0 = y;
            while (x < n && y < m && d_egal(d_fa, a1 - 1 - x, d_fb, b1 - 1 - y)) x++, y++;
            w[k] = x;
            if (!impair && delta - k >= -d && delta - k <= d && x + v[delta - k] >= n) {
                d_compare(a0, a1 - x, b0, b1 - y);
                d_compare(a1 - x0, a1, b1 - y0, b1);
                return;
            }
        }
    }
}

struct bloc { int a0, a1, b0, b1; };     /* lignes [a0,a1) remplacees par [b0,b1) */
static void d_ligne(const char *marge, const struct fich *f, int i)
{
    printf("%s%s\n", marge, f->v[i]);
    if (f->sans_fin && i == f->n - 1) puts("\\ No newline at end of file");
}
static void d_plage(int a, int b, char sep) { if (b - a > 1) printf("%d%c%d", a + 1, sep, b); else printf("%d", b > a ? a + 1 : a); }
static void d_normal(const struct fich *a, const struct fich *b, const struct bloc *h, int nh)
{
    for (int i = 0; i < nh; i++) {
        const struct bloc *c = &h[i];
        d_plage(c->a0, c->a1, ',');
        putchar(c->a0 == c->a1 ? 'a' : c->b0 == c->b1 ? 'd' : 'c');
        d_plage(c->b0, c->b1, ',');
        putchar('\n');
        for (int k = c->a0; k < c->a1; k++) d_ligne("< ", a, k);
        if (c->a1 > c->a0 && c->b1 > c->b0) puts("---");
        for (int k = c->b0; k < c->b1; k++) d_ligne("> ", b, k);
    }
}
/* -e : du dernier bloc au premier ; -f : dans l'ordre, la lettre devant */
static void d_ed(const struct fich *b, const struct bloc *h, int nh)
{
    int f = d_format == 'f';
    for (int i = f ? 0 : nh - 1; f ? i < nh : i >= 0; f ? i++ : i--) {
        const struct bloc *c = &h[i];
        int lettre = c->a0 == c->a1 ? 'a' : c->b0 == c->b1 ? 'd' : 'c';
        if (f) { putchar(lettre); d_plage(c->a0, c->a1, ' '); }
        else { d_plage(c->a0, c->a1, ','); putchar(lettre); }
        putchar('\n');
        if (c->b0 == c->b1) continue;
        int ligne = (lettre == 'a' ? c->a0 + 1 : c->a0 + 1), ouvert = 1;
        for (int k = c->b0; k < c->b1; k++, ligne++) {
            if (!ouvert) { puts("a"); ouvert = 1; }
            if (!f && !strcmp(b->v[k], ".")) {          /* un point seul fermerait la saisie */
                printf("..\n.\n%ds/.//\n", ligne);
                ouvert = 0;
            } else puts(b->v[k]);
        }
        if (ouvert) puts(".");
    }
}
static void d_entete(const char *marque, const char *nom, time_t date)
{
    char t[64];
    struct tm *tm = localtime(&date);
    strftime(t, sizeof t, d_format == 'u' ? "%Y-%m-%d %H:%M:%S.000000000 %z" : "%a %b %e %H:%M:%S %Y", tm);
    printf("%s %s\t%s\n", marque, nom, t);
}
static void d_etendu(int a, int b) { if (b - a > 1) printf("%d,%d", a + 1, b); else printf("%d", b > a ? a + 1 : a); }
static void d_contextuel(const struct fich *a, const struct fich *b, const struct bloc *h, int nh, const char *na, const char *nb)
{
    int u = d_format == 'u', c = d_contexte;
    d_entete(u ? "---" : "***", na, a->date);
    d_entete(u ? "+++" : "---", nb, b->date);
    for (int i = 0, j; i < nh; i = j) {
        /* les blocs proches sont reunis */
        for (j = i + 1; j < nh && h[j].a0 - h[j - 1].a1 <= 2 * c; j++) { }
        int a0 = h[i].a0 - c > 0 ? h[i].a0 - c : 0, b0 = h[i].b0 - (h[i].a0 - a0);
        int a1 = h[j - 1].a1 + c < a->n ? h[j - 1].a1 + c : a->n, b1 = h[j - 1].b1 + (a1 - h[j - 1].a1);
        if (u) {
            printf("@@ -");
            if (a1 - a0 == 1) printf("%d", a0 + 1); else printf("%d,%d", a1 > a0 ? a0 + 1 : a0, a1 - a0);
            printf(" +");
            if (b1 - b0 == 1) printf("%d", b0 + 1); else printf("%d,%d", b1 > b0 ? b0 + 1 : b0, b1 - b0);
            puts(" @@");
            int x = a0;
            for (int k = i; k < j; k++) {
                while (x < h[k].a0) d_ligne(" ", a, x++);
                while (x < h[k].a1) d_ligne("-", a, x++);
                for (int y = h[k].b0; y < h[k].b1; y++) d_ligne("+", b, y);
            }
            while (x < a1) d_ligne(" ", a, x++);
            continue;
        }
        int ote = 0, mis = 0;
        for (int k = i; k < j; k++) ote |= h[k].a1 > h[k].a0, mis |= h[k].b1 > h[k].b0;
        printf("***************\n*** "); d_etendu(a0, a1); puts(" ****");
        if (ote) for (int x = a0, k = i; x < a1; x++) {
            while (k < j && x >= h[k].a1) k++;
            int dans = k < j && x >= h[k].a0;
            d_ligne(!dans ? "  " : h[k].b1 > h[k].b0 ? "! " : "- ", a, x);
        }
        printf("--- "); d_etendu(b0, b1); puts(" ----");
        if (mis) for (int y = b0, k = i; y < b1; y++) {
            while (k < j && y >= h[k].b1) k++;
            int dans = k < j && y >= h[k].b0;
            d_ligne(!dans ? "  " : h[k].a1 > h[k].a0 ? "! " : "+ ", b, y);
        }
    }
}
/* 0 identiques, 1 differents, 2 erreur ; "annonce" : on est dans un dossier */
static int d_fichiers(const char *na, const char *nb, int annonce)
{
    struct fich a, b;
    if (d_lit(na, &a)) return 2;
    if (d_lit(nb, &b)) { d_libere(&a); return 2; }
    int r = 0;
    if (a.binaire || b.binaire) {
        if (a.n != b.n || !a.binaire != !b.binaire || (a.binaire && memcmp(a.donnees, b.donnees, a.n))) {
            printf("Binary files %s and %s differ\n", na, nb);
            r = 1;
        }
        goto fin;
    }
    d_ota = calloc(a.n + 1, 1); d_mis = calloc(b.n + 1, 1);
    int *v = malloc(2 * (size_t)(a.n + b.n + 4) * sizeof *v);
    struct bloc *h = malloc((a.n + b.n + 1) * sizeof *h);
    if (!d_ota || !d_mis || !v || !h) { echec("diff"); r = 2; goto fin; }
    int milieu = (a.n + b.n + 4) / 2 + 1;
    int *w = malloc(2 * (size_t)(a.n + b.n + 4) * sizeof *w);
    if (!w) { echec("diff"); r = 2; goto fin; }
    d_av = v + milieu; d_ar = w + milieu; d_fa = &a; d_fb = &b;
    d_compare(0, a.n, 0, b.n);
    int nh = 0;
    for (int i = 0, j = 0; i < a.n || j < b.n; ) {
        if (i < a.n && j < b.n && !d_ota[i] && !d_mis[j]) { i++; j++; continue; }
        struct bloc c = { i, i, j, j };
        while (i < a.n && d_ota[i]) i++;
        while (j < b.n && d_mis[j]) j++;
        c.a1 = i; c.b1 = j;
        h[nh++] = c;
    }
    if (nh) {
        r = 1;
        if (annonce) printf("diff%s %s %s\n", d_options, na, nb);
        if (!d_format) d_normal(&a, &b, h, nh);
        else if (d_format == 'e' || d_format == 'f') d_ed(&b, h, nh);
        else d_contextuel(&a, &b, h, nh, na, nb);
    }
    free(d_ota); free(d_mis); free(v); free(w); free(h);
fin:
    d_libere(&a); d_libere(&b);
    return r;
}
static int d_cmp_nom(const void *x, const void *y) { return strcmp(*(char *const *)x, *(char *const *)y); }
static char **d_liste(const char *dossier, int *n)
{
    DIR *d = opendir(dossier);
    char **v = NULL;
    *n = 0;
    if (!d) { echec(dossier); return NULL; }
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        v = realloc(v, (*n + 1) * sizeof *v);
        v[(*n)++] = strdup(e->d_name);
    }
    closedir(d);
    qsort(v, *n, sizeof *v, d_cmp_nom);
    return v ? v : malloc(1);
}
static const char *d_type(mode_t m) { return S_ISDIR(m) ? "directory" : S_ISREG(m) ? "regular file" : "special file"; }
static int d_dossiers(const char *da, const char *db, int prof)
{
    int na, nb, r = 0;
    char **a = d_liste(da, &na), **b = d_liste(db, &nb);
    if (!a || !b) return 2;
    for (int i = 0, j = 0; i < na || j < nb; ) {
        int c = i >= na ? 1 : j >= nb ? -1 : strcmp(a[i], b[j]);
        if (c) { printf("Only in %s: %s\n", c < 0 ? da : db, c < 0 ? a[i++] : b[j++]); if (r < 1) r = 1; continue; }
        char pa[PATH_MAX], pb[PATH_MAX];
        snprintf(pa, sizeof pa, "%s/%s", da, a[i]); snprintf(pb, sizeof pb, "%s/%s", db, b[j]);
        i++; j++;
        struct stat x, y;
        int s = 0;
        if (stat(pa, &x)) { echec(pa); s = 2; }
        else if (stat(pb, &y)) { echec(pb); s = 2; }
        else if (S_ISDIR(x.st_mode) && S_ISDIR(y.st_mode)) {
            if (!d_r) printf("Common subdirectories: %s and %s\n", pa, pb);
            else if (prof > 40) { dprintf(2, "diff: %s : trop de niveaux\n", pa); s = 2; }
            else s = d_dossiers(pa, pb, prof + 1);
        } else if (S_ISREG(x.st_mode) && S_ISREG(y.st_mode)) s = d_fichiers(pa, pb, 1);
        else { printf("File %s is a %s while file %s is a %s\n", pa, d_type(x.st_mode), pb, d_type(y.st_mode)); s = 1; }
        if (s > r) r = s;
    }
    for (int i = 0; i < na; i++) free(a[i]);
    for (int i = 0; i < nb; i++) free(b[i]);
    free(a); free(b);
    return r;
}
static int fait_diff(int ac, char **av)
{
    int c;
    d_format = d_b = d_r = 0; d_contexte = 3; *d_options = 0;
    optind = 1;
    while ((c = getopt(ac, av, "bcC:efruU:")) != -1) {
        char o[24];
        if (c == 'C' || c == 'U') snprintf(o, sizeof o, " -%c %s", c, optarg); else snprintf(o, sizeof o, " -%c", c);
        if (strlen(d_options) + strlen(o) < sizeof d_options) strcat(d_options, o);
        if (c == 'b') d_b = 1;
        else if (c == 'r') d_r = 1;
        else if (strchr("cCefuU", c)) {
            if (d_format) goto usage;
            d_format = c == 'C' ? 'c' : c == 'U' ? 'u' : c;
            if (c == 'C' || c == 'U') {
                char *fin;
                d_contexte = strtol(optarg, &fin, 10);
                if (*fin || d_contexte < 0 || d_contexte > 100000) goto usage;
            }
        } else goto usage;
    }
    if (ac - optind != 2) goto usage;
    const char *a = av[optind], *b = av[optind + 1];
    struct stat x, y;
    int dx = strcmp(a, "-") && !stat(a, &x) && S_ISDIR(x.st_mode), dy = strcmp(b, "-") && !stat(b, &y) && S_ISDIR(y.st_mode);
    if (dx && dy) return d_dossiers(a, b, 0);
    char p[PATH_MAX];
    if (dx || dy) {                 /* un dossier et un fichier : le fichier de meme nom dans le dossier */
        const char *f = dx ? b : a, *base = strrchr(f, '/');
        if (!strcmp(f, "-")) { dprintf(2, "diff: « - » ne se compare pas a un dossier\n"); return 2; }
        snprintf(p, sizeof p, "%s/%s", dx ? a : b, base ? base + 1 : f);
        if (dx) a = p; else b = p;
    }
    return d_fichiers(a, b, 0);
usage:
    dprintf(2, "usage: diff [-br] [-c|-e|-f|-u|-C n|-U n] fichier1 fichier2\n");
    return 2;
}
