static int fait_nl(int ac, char **av)
{
    FILE *f = ouvre(ac > 1 ? av[1] : NULL);
    char *l = NULL; size_t cap = 0; int n = 0;
    while (f && ligne_de(f, &l, &cap)) if (*l) printf("%6d\t%s\n", ++n, l); else printf("\n");
    return !f;
}
