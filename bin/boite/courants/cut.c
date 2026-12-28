/* ---------- cut, tr, tail, nl ---------- */
static int dans_liste(const char *l, long k)
{
    while (*l) {
        char *f; long a = *l == '-' ? 1 : strtol(l, &f, 10), b = a;
        if (*l != '-') l = f;
        if (*l == '-') { l++; b = isdigit(*l) ? strtol(l, &f, 10) : 0x7fffffff; if (isdigit(*l)) l = f; }
        if (k >= a && k <= b) return 1;
        if (*l == ',') l++; else break;
    }
    return 0;
}
static int fait_cut(int ac, char **av)
{
    const char *liste = NULL; int mode = 0, sep = '\t', s = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1];
        if (o == 's') { s = 1; continue; }
        if (!strcmp(av[i], "-n")) continue;       /* un octet est un caractere ici */
        const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == 'd') sep = *v; else if (o == 'f' || o == 'c' || o == 'b') mode = o, liste = v; else return 2;
    }
    if (!liste) { dprintf(2, "usage: cut -c liste | -f liste [-d c] [fichier...]\n"); return 2; }
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (mode != 'f') { for (long k = 0; l[k]; k++) if (dans_liste(liste, k + 1)) putchar(l[k]); }
            else if (!strchr(l, sep)) { if (s) continue; fputs(l, stdout); }
            else {
                long k = 1; int deja = 0;
                for (char *p = l;; k++) {
                    char *q = strchr(p, sep);
                    if (dans_liste(liste, k)) { if (deja++) putchar(sep); for (char *x = p; *x && x != q; x++) putchar(*x); }
                    if (!q) break;
                    p = q + 1;
                }
            }
            putchar('\n');
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
