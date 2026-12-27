static int fait_uudecode(int ac, char **av)
{
    int i = 1; const char *sortie = NULL;
    if (i < ac && !strncmp(av[i], "-o", 2)) { sortie = valeur(av[i] + 1, &i, ac, av); i++; if (!sortie) return usage("uudecode [-o sortie] [fichier]"); }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    char *l = NULL; size_t cap = 0; int m = -1; unsigned mode = 0; char *nom = NULL;
    while (m < 0 && ligne_de(f, &l, &cap)) {
        if (!strncmp(l, "begin ", 6)) m = 0; else if (!strncmp(l, "begin-base64 ", 13)) m = 1; else continue;
        char *p = strchr(l, ' '), *q;
        mode = strtol(p + 1, &q, 8);
        if (*q == ' ') nom = strdup(q + 1); else m = -1;
    }
    if (m < 0) { dprintf(2, "uudecode: pas de ligne begin\n"); return 1; }
    if (!sortie) sortie = nom;
    int d = !strcmp(sortie, "/dev/stdout") || !strcmp(sortie, "-") ? 1 : open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (d < 0) { echec(sortie); return 1; }
    int fini = 0;
    while (!fini && ligne_de(f, &l, &cap)) {
        unsigned char b[512]; size_t n = 0; unsigned v = 0; int bits = 0;
        if (m) {
            if (!strcmp(l, "====")) { fini = 1; break; }
            for (char *p = l; *p && *p != '=' && n < sizeof b; p++) {
                const char *c = strchr(b64, *p);
                if (!c) continue;
                v = v << 6 | (c - b64); bits += 6;
                if (bits >= 8) bits -= 8, b[n++] = v >> bits;
            }
        } else {
            if (!strcmp(l, "end")) { fini = 1; break; }
            size_t voulu = *l ? (*l - 32) & 63 : 0, lg = strlen(l);
            for (size_t k = 1; n < voulu; k++) {
                v = v << 6 | (k < lg ? (l[k] - 32) & 63 : 0); bits += 6;
                if (bits >= 8) bits -= 8, b[n++] = v >> bits;
            }
        }
        if (n && write(d, b, n) != (ssize_t)n) { echec(sortie); return 1; }
    }
    if (d != 1) { fchmod(d, mode & 0777); close(d); }
    ferme(f);
    if (!fini) { dprintf(2, "uudecode: fin manquante\n"); return 1; }
    return erreur;
}
