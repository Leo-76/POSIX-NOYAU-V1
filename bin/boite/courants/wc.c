/* wc [-c|-m] [-lw] [fichier...] : lignes, mots, octets ou caracteres (selon LC_CTYPE) */
static void wc_ligne(const long v[3], int choix, const char *nom)
{
    for (int k = 0, deja = 0; k < 3; k++) if (choix & (1 << k)) printf(deja++ ? " %ld" : "%ld", v[k]);
    if (nom) printf(" %s", nom);
    printf("\n");
}
static int fait_wc(int ac, char **av)
{
    int i = 1, choix = 0, statut = 0, car = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'l') choix |= 1;
            else if (*p == 'w') choix |= 2;
            else if (*p == 'c' || *p == 'm') choix |= 4, car = *p == 'm';
            else { dprintf(2, "usage: wc [-c|-m] [-lw] [fichier...]\n"); return 2; }
        }
    }
    if (!choix) choix = 7;
    car &= MB_CUR_MAX > 1;
    int nb = ac - i;
    long total[3] = { 0 };
    for (int k = 0; k < (nb ? nb : 1); k++) {
        const char *nom = nb ? av[i + k] : NULL;
        int f = !nom || !strcmp(nom, "-") ? 0 : open(nom, O_RDONLY);
        if (f < 0) { dprintf(2, "wc: %s: %s\n", nom, strerror(errno)); statut = 1; continue; }
        char b[4096]; ssize_t n; long v[3] = { 0 }; int dans = 0;
        while ((n = read(f, b, sizeof b)) > 0)
            for (ssize_t j = 0; j < n; j++) {
                v[2] += !car || (b[j] & 0xc0) != 0x80;    /* UTF-8 : les octets de suite ne comptent pas */
                v[0] += b[j] == '\n';
                if (isspace((unsigned char)b[j])) dans = 0; else if (!dans) dans = 1, v[1]++;
            }
        if (n < 0) { dprintf(2, "wc: %s: %s\n", nom ? nom : "-", strerror(errno)); statut = 1; }
        if (f) close(f);
        if (n < 0) continue;
        for (int j = 0; j < 3; j++) total[j] += v[j];
        wc_ligne(v, choix, nom);
    }
    if (nb > 1) wc_ligne(total, choix, "total");
    return statut;
}
