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
