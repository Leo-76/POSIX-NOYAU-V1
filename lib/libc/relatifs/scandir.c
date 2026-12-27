int scandir(const char *p, struct dirent ***liste, int (*choisit)(const struct dirent *), int (*compare)(const struct dirent **, const struct dirent **))
{
    DIR *d = opendir(p);
    if (!d) return -1;
    struct dirent **v = NULL; int n = 0, cap = 0, avant = errno;
    for (struct dirent *e; (errno = 0, e = readdir(d));) {
        if (choisit && !choisit(e)) continue;
        if (n == cap) {
            struct dirent **w = realloc(v, (cap = cap * 2 + 16) * sizeof *w);
            if (!w) goto rate;
            v = w;
        }
        if (!(v[n] = malloc(sizeof *e))) goto rate;
        memcpy(v[n++], e, sizeof *e);
    }
    closedir(d);
    if (compare && n) qsort(v, n, sizeof *v, (int (*)(const void *, const void *))compare);
    errno = avant;
    *liste = v;
    return n;
rate:
    while (n) free(v[--n]);
    free(v); closedir(d); errno = ENOMEM;
    return -1;
}
