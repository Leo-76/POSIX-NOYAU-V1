static int fait_pax(int ac, char **av)
{
    static struct pax x; int i = 1, lire = 0, ecrire = 0; const char *archive = NULL;
    static const char *u = "pax [-r|-w] [-dkvHL] [-f archive] [-x ustar] [motif|fichier...] ; pax -rw [-dkv] fichier... repertoire";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'r') lire = 1; else if (*o == 'w') ecrire = 1; else if (*o == 'v') x.verbeux = 1;
            else if (*o == 'H' || *o == 'L') x.suivre = *o;
            else if (*o == 'k') x.sans_ecraser = 1; else if (*o == 'd') x.seul = 1;
            else if (*o == 'f' || *o == 'x') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'f') archive = v; else if (strcmp(v, "ustar")) { dprintf(2, "pax: seul le format ustar est pris en charge\n"); return 1; }
                break;
            } else { dprintf(2, "pax: -%c non pris en charge\n", *o); return 1; }
        }
    }
    struct stat s;
    if (lire && ecrire) {                       /* copie : l'archive passe par un fichier temporaire */
        if (ac - i < 2 || archive) return usage(u);
        const char *dest = av[ac - 1];
        if (stat(dest, &s) || !S_ISDIR(s.st_mode)) { dprintf(2, "pax: %s n'est pas un repertoire\n", dest); return 1; }
        char t[] = "/tmp/paxXXXXXX";
        if ((x.fd = mkstemp(t)) < 0) { echec("pax"); return 1; }
        unlink(t);
        fstat(x.fd, &s); x.archive = s.st_ino;
        for (; i < ac - 1; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        static char zero[1024]; pax_met(&x, zero, 1024);
        lseek(x.fd, 0, SEEK_SET);
        x.archive = 0;
        if (chdir(dest)) { echec(dest); return 1; }
        return pax_parcourt(&x, 1);
    }
    if (ecrire) {
        x.fd = archive ? open(archive, O_WRONLY | O_CREAT | O_TRUNC, 0666) : 1;
        if (x.fd < 0) { echec(archive); return 1; }
        if (archive && !fstat(x.fd, &s)) x.archive = s.st_ino;
        if (i < ac) for (; i < ac; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        else {                                  /* noms lus sur l'entree, sans descendre */
            char *l = NULL; size_t cap = 0; x.seul = 1;
            while (ligne_de(stdin, &l, &cap)) if (*l) pax_ajoute(&x, l);
        }
        static char zero[1024]; pax_met(&x, zero, 1024);
        return erreur;
    }
    x.fd = archive ? open(archive, O_RDONLY) : 0;
    if (x.fd < 0) { echec(archive); return 1; }
    x.motifs = av + i; x.nm = ac - i; x.trouves = calloc(x.nm + 1, sizeof *x.trouves);
    return pax_parcourt(&x, lire);
}
