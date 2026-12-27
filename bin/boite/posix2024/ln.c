/* ---------- ln ---------- */
static int fait_ln(int ac, char **av)
{
    static const char *u = "ln [-fs] [-L|-P] source [cible] | source... repertoire";
    int i = 1, f = 0, sym = 0, suit = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') f = 1; else if (*o == 's') sym = 1; else if (*o == 'L') suit = 1; else if (*o == 'P') suit = 0;
            else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    struct stat s, d;
    const char *cible = ac - i > 1 ? av[ac - 1] : ".";
    int n = ac - i > 1 ? ac - i - 1 : 1;
    int dossier = !stat(cible, &s) && S_ISDIR(s.st_mode);
    if (n > 1 && !dossier) { dprintf(2, "ln: %s n'est pas un repertoire\n", cible); return 1; }
    for (int k = 0; k < n; k++) {
        const char *de = av[i + k];
        char *vers = dossier ? joint(cible, dernier(de)) : strdup(cible);
        char reel[PATH_MAX];
        const char *source = de;
        if (!sym && suit) { if (!(source = realpath(de, reel))) { echec(de); free(vers); continue; } }
        if (!lstat(vers, &d)) {
            if (!f) { errno = EEXIST; echec(vers); free(vers); continue; }
            /* ne pas detruire la source en remplacant la cible par elle-meme */
            if (!lstat(source, &s) && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "ln: %s et %s : meme fichier\n", de, vers); erreur = 1; free(vers); continue; }
            if (unlink(vers)) { echec(vers); free(vers); continue; }
        }
        if (sym ? symlink(de, vers) : link(source, vers)) echec(vers);
        free(vers);
    }
    return erreur;
}
