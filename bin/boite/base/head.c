/* head [-c octets | -n lignes] [fichier...] */
static int fait_head(int ac, char **av)
{
    long max = 10; int i = 1, octets = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        const char *v = av[i] + 1;
        if (*v == 'n' || *v == 'c') { octets = *v == 'c'; v = v[1] ? v + 1 : ++i < ac ? av[i] : ""; }
        char *f; max = strtol(v, &f, 10);
        if (!*v || *f || max < 0) { dprintf(2, "usage: head [-c octets | -n lignes] [fichier...]\n"); return 2; }
    }
    int plusieurs = ac - i > 1, deja = 0;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        int f = nom && strcmp(nom, "-") ? open(nom, O_RDONLY) : 0; char x;
        if (f < 0) { echec(nom); continue; }
        if (plusieurs) dprintf(1, "%s==> %s <==\n", deja++ ? "\n" : "", nom);
        if (octets) {                            /* des octets : par blocs */
            char bloc[4096];
            for (long reste = max, n; reste > 0 && (n = read(f, bloc, reste < 4096 ? reste : 4096)) > 0; reste -= n) write(1, bloc, n);
        } else for (long reste = max; reste > 0 && read(f, &x, 1) == 1;) { write(1, &x, 1); if (x == '\n') reste--; }
        if (f) close(f);
    } while (++i < ac);
    return erreur;
}
