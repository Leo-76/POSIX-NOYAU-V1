static const char *mode_voulu;
static void change_mode(const char *chemin, const struct stat *s, int lien)
{
    mode_t m;
    if (lien) return;                   /* un lien rencontre n'a pas de droits a lui */
    if (lit_mode(mode_voulu, s->st_mode, S_ISDIR(s->st_mode), &m)) return;
    if (chmod(chemin, m)) echec(chemin);
}
static int fait_chmod(int ac, char **av)
{
    static const char *u = "chmod [-R] mode fichier...";
    int i = 1, r = 0;
    for (; i < ac && !strcmp(av[i], "-R"); i++) r = 1;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (ac - i < 2) return usage(u);
    mode_t m;
    mode_voulu = av[i++];
    if (lit_mode(mode_voulu, 0, 0, &m)) return usage(u);
    for (; i < ac; i++) arbre(av[i], r, 1, 0, change_mode);
    return erreur;
}
