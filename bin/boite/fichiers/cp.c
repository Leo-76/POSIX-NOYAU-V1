/* destination finale : dans le dossier cible, ou la cible elle-meme */
static void vers_cible(int ac, char **av, int i, const char *qui, void (*agit)(const char *, const char *))
{
    struct stat c; const char *cible = av[ac - 1];
    int dossier = !stat(cible, &c) && S_ISDIR(c.st_mode);
    if (ac - i > 2 && !dossier) { dprintf(2, "%s: %s n'est pas un dossier\n", qui, cible); erreur = 1; return; }
    for (; i < ac - 1; i++) {
        char *v = dossier ? joint(cible, dernier(av[i])) : strdup(cible);
        agit(av[i], v); free(v);
    }
}
static void cp_un(const char *de, const char *vers) { cp_vu = 0; copie(de, vers, 0); }
static int fait_cp(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') cp_i = 1; else if (*o == 'f') cp_f = 1; else if (*o == 'p') cp_p = 1;
            else if (*o == 'r' || *o == 'R') cp_r = 1; else if (*o == 'H' || *o == 'L' || *o == 'P') cp_suivre = *o;
            else { dprintf(2, "cp: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (ac - i < 2) { dprintf(2, "usage: cp [-fiprR] source... cible\n"); return 2; }
    vers_cible(ac, av, i, "cp", cp_un);
    return erreur;
}
