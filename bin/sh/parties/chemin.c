static int meme_repertoire(const char *a, const char *b)
{
    struct stat x, y;
    return !stat(a, &x) && !stat(b, &y) && x.st_ino == y.st_ino && x.st_dev == y.st_dev;
}
/* depart/d sans « . » ni « .. », les liens gardes ; 0 si le chemin ne tient pas ou n'a pas de sens */
static int chemin_logique(const char *depart, const char *d, char *res, size_t taille)
{
    char tout[2 * PATH_MAX];
    if (snprintf(tout, sizeof tout, "%s/%s", *d == '/' ? "" : depart, d) >= (int)sizeof tout) return 0;
    size_t n = 0;
    for (char *p = tout; *p;) {
        while (*p == '/') p++;
        size_t l = strcspn(p, "/");
        if (!l) break;
        if (l == 2 && p[0] == '.' && p[1] == '.') {
            struct stat st;
            res[n] = 0;
            if (n && (stat(res, &st) || !S_ISDIR(st.st_mode))) return 0;
            while (n && res[--n] != '/') { }
        } else if (l != 1 || *p != '.') {
            if (n + l + 2 > taille) return 0;
            res[n++] = '/';
            memcpy(res + n, p, l);
            n += l;
        }
        p += l;
    }
    if (!n) res[n++] = '/';
    res[n] = 0;
    return 1;
}
