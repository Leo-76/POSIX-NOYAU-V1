static int mv_i, mv_f;
static void deplace(const char *de, const char *vers)
{
    struct stat s, d;
    if (lstat(de, &s)) { echec(de); return; }
    if (!lstat(vers, &d)) {
        if (s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "mv: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
        if (!mv_f && (mv_i || (isatty(0) && !S_ISLNK(d.st_mode) && access(vers, W_OK))) && !demande("mv: remplacer", vers)) return;
        if (!S_ISDIR(s.st_mode) != !S_ISDIR(d.st_mode)) { dprintf(2, "mv: %s et %s : types differents\n", de, vers); erreur = 1; return; }
    }
    if (!rename(de, vers)) return;
    if (errno != EXDEV) { echec(vers); return; }
    /* d'un systeme de fichiers a l'autre (/disque) : copier puis supprimer la source */
    if (!lstat(vers, &d) && (S_ISDIR(d.st_mode) ? rmdir(vers) : unlink(vers))) { echec(vers); return; }
    int avant = erreur; erreur = 0; cp_vu = 0; cp_r = cp_p = 1; cp_suivre = 'P';
    copie(de, vers, 0);
    if (!erreur) { rm_r = rm_f = 1; efface(de, 0); }
    erreur |= avant;
}
static int fait_mv(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') mv_i = 1, mv_f = 0; else if (*o == 'f') mv_f = 1, mv_i = 0;
            else { dprintf(2, "mv: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (ac - i < 2) { dprintf(2, "usage: mv [-fi] source... cible\n"); return 2; }
    vers_cible(ac, av, i, "mv", deplace);
    return erreur;
}
