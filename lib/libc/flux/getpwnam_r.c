static struct group *cherche_gr(const char *nom, gid_t id)
{
    struct group *g;
    endgrent();
    while ((g = getgrent())) if (nom ? !strcmp(g->gr_name, nom) : g->gr_gid == id) break;
    endgrent();
    return g;
}
/* les formes reentrantes : la ligne et les membres sont ranges dans le tampon de l'appelant */
static int cherche_r(const char *chemin, const char *nom, unsigned id, int nchamps, char *tampon, size_t n, char **c)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return errno;
    char l[512];
    int e = -1;                                     /* -1 : absent */
    while (fgets(l, sizeof l, f)) {
        char copie[512];
        strcpy(copie, l);
        if (champs(copie, c, nchamps) != nchamps || (nom ? strcmp(c[0], nom) : (unsigned)atoi(c[2]) != id)) continue;
        if (strlen(l) + 1 > n) e = ERANGE;
        else { strcpy(tampon, l); champs(tampon, c, nchamps); e = 0; }
        break;
    }
    fclose(f);
    return e;
}
static int pw_r(const char *nom, uid_t u, struct passwd *p, char *t, size_t n, struct passwd **r)
{
    char *c[7];
    int e = cherche_r("/etc/passwd", nom, u, 7, t, n, c);
    *r = NULL;
    if (e) return e < 0 ? 0 : e;
    *p = (struct passwd){ c[0], c[1], atoi(c[2]), atoi(c[3]), c[4], c[5], c[6] };
    *r = p;
    return 0;
}
int getpwnam_r(const char *nom, struct passwd *p, char *t, size_t n, struct passwd **r) { return pw_r(nom, 0, p, t, n, r); }
