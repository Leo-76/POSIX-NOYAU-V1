static int fait_ed(int ac, char **av)
{
    static struct ed e; int i = 1, echecs = 0;
    e.invite = "*";
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!av[i][1] || !strcmp(av[i], "-s")) e.silence = 1;
        else if (av[i][1] == 'p') { e.invite = valeur(av[i] + 1, &i, ac, av); e.prompt = 1; if (!e.invite) return usage("ed [-s] [-p invite] [fichier]"); }
        else return usage("ed [-s] [-p invite] [fichier]");
    }
    ed_place(&e, 1);
    if (i < ac) {
        strncpy(e.nom, av[i], sizeof e.nom - 1);
        ed_lit(&e, e.nom, 0);
        e.modifie = 0;
    }
    char *t = NULL; size_t cap = 0; int tty = isatty(0);
    for (;;) {
        if (e.prompt) fputs(e.invite, stdout);
        fflush(stdout);
        int fin = !ligne_de(stdin, &t, &cap);
        int r = ed_commande(&e, fin ? "q" : t);
        if (r < 0) {
            puts("?"); if (e.aide) puts(e.erreur);
            echecs = 1;
            if (!tty) { fflush(stdout); return 1; }     /* un script s'arrete a la premiere erreur */
        } else if (r) break;
        else if (fin) break;
    }
    fflush(stdout);
    return tty ? 0 : echecs;
}
