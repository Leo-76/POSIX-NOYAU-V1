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
