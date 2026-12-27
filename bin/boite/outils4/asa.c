/* ---------- asa, logger, locale, mesg ---------- */
static int fait_asa(int ac, char **av)
{
    char *l = NULL; size_t cap = 0; int i = 1, deja = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (*l == '+') { if (deja) putchar('\r'); }
            else {
                if (deja) putchar('\n');
                if (*l == '0') putchar('\n'); else if (*l == '1') putchar('\f');
            }
            fputs(*l ? l + 1 : l, stdout); deja = 1;
        }
        ferme(f);
    } while (++i < ac);
    if (deja) putchar('\n');
    return erreur;
}
