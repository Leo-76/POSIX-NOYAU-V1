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
