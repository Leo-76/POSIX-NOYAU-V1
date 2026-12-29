/* fold, cal, logname, nohup, more et stty : options usuelles seulement */

static int fait_fold(int ac, char **av)
{
    int i = 1, octets = 0, mots = 0; long larg = 80;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'b') octets = 1; else if (*o == 's') mots = 1;
            else if (*o == 'w') { larg = atol(o[1] ? o + 1 : ++i < ac ? av[i] : ""); break; }
            else { dprintf(2, "fold: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (larg < 1 || larg > 4096) { dprintf(2, "fold: largeur invalide\n"); return 2; }
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            const char *p = l;
            for (;;) {
                long col = 0; size_t n = 0, coupe = 0;
                for (size_t k; p[n]; n += k) {
                    for (k = 1; MB_CUR_MAX > 1 && (p[n + k] & 0xC0) == 0x80; k++) { }   /* un caractere entier */
                    long c = col + (octets ? (long)k : 1);
                    if (!octets && p[n] == '\t') c = col + 8 - col % 8;
                    else if (!octets && p[n] == '\b') c = col ? col - 1 : 0;
                    else if (!octets && p[n] == '\r') c = 0;
                    if (c > larg && n) break;
                    col = c;
                    if (p[n] == ' ' || p[n] == '\t') coupe = n + 1;
                }
                if (p[n] && mots && coupe) n = coupe;
                fwrite(p, 1, n, stdout); putchar('\n');
                p += n;
                if (!*p) break;
            }
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
