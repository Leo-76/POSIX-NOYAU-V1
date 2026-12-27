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
