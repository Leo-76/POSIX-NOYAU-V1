/* chown et chgrp [-h] [-R [-H|-L|-P]] */
static uid_t nouvel_uid;
static gid_t nouveau_gid;
static int sur_le_lien;
static void change_maitre(const char *chemin, const struct stat *s, int lien)
{
    if ((lien || sur_le_lien ? lchown : chown)(chemin, nouvel_uid, nouveau_gid)) echec(chemin);
}
static int numero(const char *t, unsigned *n)
{
    char *f;
    *n = strtoul(t, &f, 10);
    return *t && !*f;
}
static int fait_chown(int ac, char **av, int groupe)
{
    const char *u = groupe ? "chgrp [-h] [-R [-H|-L|-P]] groupe fichier..."
                           : "chown [-h] [-R [-H|-L|-P]] proprietaire[:groupe] fichier...";
    int i = 1, r = 0, suivre = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'R') r = 1; else if (*o == 'h') sur_le_lien = 1; else if (*o == 'H') suivre = 1;
            else if (*o == 'L') suivre = 2; else if (*o == 'P') suivre = 0; else return usage(u);
        }
    }
    if (ac - i < 2) return usage(u);
    if (!r) suivre = sur_le_lien ? 0 : 2;
    char *nom = av[i++], *g = groupe ? nom : strchr(nom, ':');
    unsigned n;
    nouvel_uid = (uid_t)-1; nouveau_gid = (gid_t)-1;
    if (!groupe) {
        if (g) *g++ = 0;
        struct passwd *p = getpwnam(nom);
        if (p) nouvel_uid = p->pw_uid; else if (numero(nom, &n)) nouvel_uid = n;
        else { dprintf(2, "chown: proprietaire inconnu : %s\n", nom); return 1; }
    }
    if (g) {
        struct group *gr = getgrnam(g);
        if (gr) nouveau_gid = gr->gr_gid; else if (numero(g, &n)) nouveau_gid = n;
        else { dprintf(2, "%s: groupe inconnu : %s\n", groupe ? "chgrp" : "chown", g); return 1; }
    }
    for (; i < ac; i++) arbre(av[i], r, suivre, 0, change_maitre);
    return erreur;
}
