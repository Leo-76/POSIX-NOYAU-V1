static int fait_uname(int ac, char **av)
{
    int choix = 0;
    for (int i = 1; i < ac; i++) {
        if (av[i][0] != '-' || !av[i][1]) { dprintf(2, "usage: uname [-asnrvm]\n"); return 1; }
        for (char *p = av[i] + 1; *p; p++) {
            const char *o = strchr("snrvm", *p);
            if (*p == 'a') choix = 31;
            else if (o) choix |= 1 << (o - "snrvm");
            else { dprintf(2, "usage: uname [-asnrvm]\n"); return 1; }
        }
    }
    struct utsname u; uname(&u);
    const char *v[] = { u.sysname, u.nodename, u.release, u.version, u.machine };
    if (!choix) choix = 1;
    for (int k = 0, deja = 0; k < 5; k++) if (choix & (1 << k)) printf(deja++ ? " %s" : "%s", v[k]);
    printf("\n");

    return erreur;
}
