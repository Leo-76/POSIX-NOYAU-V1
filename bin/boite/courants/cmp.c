static int fait_cmp(int ac, char **av)
{
    static const char *u = "cmp [-l|-s] fichier1 fichier2";
    int i = 1, s = 0, tout = 0, differe = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-s")) s = 1; else if (!strcmp(av[i], "-l")) tout = 1; else { usage(u); return 2; }
    }
    if (ac - i != 2 || (s && tout)) { usage(u); return 2; }
    FILE *a = ouvre(av[i]), *b = ouvre(av[i + 1]);
    if (!a || !b) return 2;
    long n = 1, l = 1;
    for (;; n++) {
        int x = fgetc(a), y = fgetc(b);
        if (x != y) {
            if (x == EOF || y == EOF) { if (!s) dprintf(2, "cmp: fin de %s atteinte\n", av[i + (y == EOF)]); return 1; }
            if (tout) { printf("%ld %o %o\n", n, x, y); differe = 1; continue; }
            if (!s) printf("%s %s differ: char %ld, line %ld\n", av[i], av[i + 1], n, l);
            return 1;
        }
        if (x == EOF) return differe;
        if (x == '\n') l++;
    }
}
