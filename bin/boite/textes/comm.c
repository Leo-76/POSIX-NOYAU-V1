static int fait_comm(int ac, char **av)
{
    int montre = 7, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
        if (!strcmp(av[i], "--")) { i++; break; }
        else for (char *p = av[i] + 1; *p; p++)
            if (*p >= '1' && *p <= '3') montre &= ~(1 << (*p - '1')); else { dprintf(2, "usage: comm [-123] f1 f2\n"); return 2; }
    if (ac - i != 2) { dprintf(2, "usage: comm [-123] f1 f2\n"); return 2; }
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, i + 1, av, i); lit_tout(&b, ac, av, i + 1);
    for (int x = 0, y = 0; x < a.n || y < b.n; ) {
        int r = x >= a.n ? 1 : y >= b.n ? -1 : strcmp(a.v[x], b.v[y]);
        int col = r < 0 ? 0 : r > 0 ? 1 : 2;
        const char *l = r > 0 ? b.v[y] : a.v[x];
        if (montre & (1 << col)) { for (int k = 0; k < col; k++) if (montre & (1 << k)) putchar('\t'); puts(l); }
        if (r <= 0) x++;
        if (r >= 0) y++;
    }
    return erreur;
}
