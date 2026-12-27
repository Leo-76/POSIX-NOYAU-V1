static int fait_split(int ac, char **av)
{
    long lignes = 1000, octets = 0; int largeur = 2, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1]; const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == 'l') lignes = atol(v); else if (o == 'b') octets = taille_de(v); else if (o == 'a') largeur = atoi(v);
        else { dprintf(2, "usage: split [-l n | -b n] [-a n] [fichier [prefixe]]\n"); return 2; }
    }
    if (lignes < 1 || octets < 0 || largeur < 1 || largeur > 8) { dprintf(2, "split: nombre invalide\n"); return 2; }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    const char *prefixe = i + 1 < ac ? av[i + 1] : "x";
    if (!f) return 1;
    FILE *s = NULL; long num = 0, dans = 0; int c;
    while ((c = fgetc(f)) != EOF) {
        if (!s) {
            char nom[PATH_MAX]; size_t p = strlen(prefixe);
            if (p + largeur >= sizeof nom) return 1;
            strcpy(nom, prefixe);
            long v = num++;
            for (int k = largeur - 1; k >= 0; k--, v /= 26) nom[p + k] = 'a' + v % 26;
            nom[p + largeur] = 0;
            if (v) { dprintf(2, "split: trop de morceaux\n"); return 1; }
            if (!(s = fopen(nom, "w"))) { echec(nom); return 1; }
        }
        fputc(c, s);
        if (octets ? ++dans == octets : c == '\n' && ++dans == lignes) { fclose(s); s = NULL; dans = 0; }
    }
    if (s) fclose(s);
    return erreur;
}
