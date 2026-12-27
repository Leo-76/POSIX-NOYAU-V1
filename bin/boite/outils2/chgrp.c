/* Second lot d'utilitaires (chgrp comm join paste split tty cksum dd diff ps), options usuelles seulement */

static int fait_chgrp(int ac, char **av)
{
    int h = ac > 1 && !strcmp(av[1], "-h");
    if (h) av++, ac--;
    if (ac < 3) { dprintf(2, "usage: chgrp [-h] groupe fichier...\n"); return 2; }
    char *fin; struct group *g = getgrnam(av[1]);
    gid_t gid = g ? g->gr_gid : (gid_t)strtoul(av[1], &fin, 10);
    if (!g && (!*av[1] || *fin)) { dprintf(2, "chgrp: groupe inconnu : %s\n", av[1]); return 1; }
    for (int i = 2; i < ac; i++) if (h ? lchown(av[i], (uid_t)-1, gid) : chown(av[i], (uid_t)-1, gid)) echec(av[i]);
    return erreur;
}
