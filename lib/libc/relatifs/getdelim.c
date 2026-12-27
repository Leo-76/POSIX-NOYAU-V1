/* ---------- lignes et chaines ---------- */
ssize_t getdelim(char **restrict ligne, size_t *restrict n, int sep, FILE *restrict f)
{
    if (!ligne || !n) { errno = EINVAL; return -1; }
    size_t l = 0; int c;
    flockfile(f);
    while ((c = getc(f)) != EOF) {
        if (!*ligne || l + 2 > *n) {
            size_t cap = *n * 2 > l + 128 ? *n * 2 : l + 128;
            char *t = realloc(*ligne, cap);
            if (!t) { funlockfile(f); errno = ENOMEM; return -1; }
            *ligne = t; *n = cap;
        }
        (*ligne)[l++] = (char)c;
        if (c == (unsigned char)sep) break;
    }
    funlockfile(f);
    if (!l || ferror(f)) return -1;
    (*ligne)[l] = 0;
    return (ssize_t)l;
}
