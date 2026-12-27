static int fait_tic(int ac, char **av)
{
    const char *dossier = getenv("TERMINFO");
    int verifie = 0, i = 1, r = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-o") && i + 1 < ac) dossier = av[++i];
        else if (!strcmp(av[i], "-c")) verifie = 1;
        else goto usage;
    }
    if (i >= ac) goto usage;
    if (!dossier) { dossier = "/usr/share/terminfo"; if (!verifie) { mkdir("/usr", 0755); mkdir("/usr/share", 0755); } }
    for (; i < ac; i++) {
        int f = strcmp(av[i], "-") ? open(av[i], O_RDONLY) : 0;
        if (f < 0) { perror(av[i]); r = 1; continue; }
        static char texte[65536];
        size_t n = 0; ssize_t l;
        while (n < sizeof texte - 1 && (l = read(f, texte + n, sizeof texte - 1 - n)) > 0) n += l;
        texte[n] = 0;
        if (f) close(f);
        __ti_source = texte;                                   /* "use=" cherche d'abord dans ce fichier */
        for (const char *p = texte; *p; ) {
            const char *suite; int faute;
            TERMINAL *t = __ti_analyse(p, &suite, &faute);
            if (faute) { dprintf(2, "tic: %s: description incorrecte (ligne %d de l'entree)\n", av[i], faute); r = 1; break; }
            if (!t) break;
            if (!verifie && __ti_compile(t, dossier)) { perror(dossier); r = 1; }
            del_curterm(t);
            p = suite;
        }
        __ti_source = NULL;
    }
    return r;
usage:
    dprintf(2, "usage: tic [-c] [-o dossier] fichier...\n");
    return 2;
}
