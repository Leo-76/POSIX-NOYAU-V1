static int fait_untic(int ac, char **av)
{
    struct ic_opt o = { 1, 0, 60, 'i' };
    const char *nom = NULL, *fichier = NULL;
    int i = 1;
    if (i < ac && !strcmp(av[i], "-f")) { if (i + 1 >= ac) goto usage; fichier = av[i + 1]; i += 2; }
    else if (i < ac) nom = av[i++];
    if (i != ac) goto usage;
    TERMINAL *t;
    if (fichier) t = __ti_lit_compile(fichier);
    else {
        if (!nom) nom = getenv("TERM") && *getenv("TERM") ? getenv("TERM") : "noyau";
        t = __ti_charge(nom);
    }
    if (!t) { dprintf(2, "untic: %s: description introuvable\n", fichier ? fichier : nom); return 1; }
    qsort(t->c, t->n, sizeof *t->c, ic_ordre);
    ic_decrit(t, &o);
    return 0;
usage:
    dprintf(2, "usage: untic [-f fichier]\n       untic [type]\n");
    return 2;
}
