static int gr_r(const char *nom, gid_t id, struct group *g, char *t, size_t n, struct group **r)
{
    char *c[4];
    int e = cherche_r("/etc/group", nom, id, 4, t, n, c);
    *r = NULL;
    if (e) return e < 0 ? 0 : e;
    /* le tableau des membres se loge apres la ligne, aligne */
    size_t pris = c[3] + strlen(c[3]) + 1 - t, debut = (pris + 7) & ~(size_t)7;
    int nb = 0;
    for (const char *m = c[3]; *m; m += strcspn(m, ","), m += *m == ',') nb++;
    if (debut + (nb + 1) * sizeof(char *) > n) return ERANGE;
    char **membres = (char **)(t + debut);
    int k = 0;
    for (char *m = c[3]; *m; ) { membres[k++] = m; m += strcspn(m, ","); if (*m) *m++ = 0; }
    membres[k] = NULL;
    *g = (struct group){ c[0], c[1], atoi(c[2]), membres };
    *r = g;
    return 0;
}
int getgrnam_r(const char *nom, struct group *g, char *t, size_t n, struct group **r) { return gr_r(nom, 0, g, t, n, r); }
