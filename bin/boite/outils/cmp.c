static int fait_cmp(int ac, char **av)
{
    int s = ac > 1 && !strcmp(av[1], "-s"), i = 1 + s;
    if (ac - i < 2) return 2;
    FILE *a = ouvre(av[i]), *b = ouvre(av[i + 1]);
    if (!a || !b) return 2;
    long n = 1, l = 1;
    for (;; n++) {
        int x = fgetc(a), y = fgetc(b);
        if (x != y) {
            if (!s) { if (x == EOF || y == EOF) dprintf(2, "cmp: fin de %s atteinte\n", av[i + (y == EOF)]); else printf("%s %s differ: char %ld, line %ld\n", av[i], av[i + 1], n, l); }
            return 1;
        }
        if (x == EOF) return 0;
        if (x == '\n') l++;
    }
}
