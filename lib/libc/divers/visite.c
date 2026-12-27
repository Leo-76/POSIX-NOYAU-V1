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
