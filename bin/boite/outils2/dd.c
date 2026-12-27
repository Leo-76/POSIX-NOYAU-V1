static long taille_de(const char *s)
{
    char *fin; long v = strtol(s, &fin, 10);
    if (*fin == 'k') v *= 1024, fin++; else if (*fin == 'b') v *= 512, fin++;
    return *fin ? -1 : v;
}
static int fait_dd(int ac, char **av)
{
    const char *si = NULL, *of = NULL; long bs = 512, nb = -1, saute = 0, place = 0; int tronque = 1;
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (!strncmp(a, "if=", 3)) si = a + 3;
        else if (!strncmp(a, "of=", 3)) of = a + 3;
        else if (!strncmp(a, "bs=", 3)) bs = taille_de(a + 3);
        else if (!strncmp(a, "count=", 6)) nb = taille_de(a + 6);
        else if (!strncmp(a, "skip=", 5)) saute = taille_de(a + 5);
        else if (!strncmp(a, "seek=", 5)) place = taille_de(a + 5);
        else if (!strcmp(a, "conv=notrunc")) tronque = 0;
        else { dprintf(2, "dd: operande non pris en charge : %s\n", a); return 2; }
    }
    if (bs <= 0 || bs > 1 << 20 || saute < 0 || place < 0) { dprintf(2, "dd: nombre invalide\n"); return 2; }
    int e = si ? open(si, O_RDONLY) : 0, s = of ? open(of, O_WRONLY | O_CREAT, 0666) : 1;
    if (e < 0) { echec(si); return 1; }
    if (s < 0) { echec(of); return 1; }
    char *b = malloc(bs);
    if (!b) { echec("dd"); return 1; }
    for (long k = 0; k < saute; k++) if (read(e, b, bs) <= 0) break;
    if (of) {
        if (place && lseek(s, place * bs, SEEK_SET) < 0) { echec(of); return 1; }
        if (tronque && ftruncate(s, place * bs)) { echec(of); return 1; }
    }
    long plein = 0, partiel = 0, plein_s = 0, partiel_s = 0; ssize_t r = 0;
    while (nb < 0 || plein + partiel < nb) {
        if ((r = read(e, b, bs)) <= 0) break;
        if (r == bs) plein++; else partiel++;
        if (write(s, b, r) != r) { echec("ecriture"); break; }
        if (r == bs) plein_s++; else partiel_s++;
    }
    if (r < 0) echec("lecture");
    dprintf(2, "%ld+%ld records in\n%ld+%ld records out\n", plein, partiel, plein_s, partiel_s);
    return erreur;
}
