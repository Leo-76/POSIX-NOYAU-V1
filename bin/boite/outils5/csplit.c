/* ---------- csplit ---------- */
struct csplit { struct lignes t; const char *prefixe; int chiffres, garde, muet, nb; };
static int csplit_piece(struct csplit *c, int de, int a)
{
    char nom[PATH_MAX];
    snprintf(nom, sizeof nom, "%s%0*d", c->prefixe, c->chiffres, c->nb);
    FILE *f = fopen(nom, "w");
    if (!f) { echec(nom); return 0; }
    long octets = 0;
    for (int i = de; i < a; i++) { fputs(c->t.v[i], f); fputc('\n', f); octets += strlen(c->t.v[i]) + 1; }
    if (fclose(f)) { echec(nom); return 0; }
    c->nb++;
    if (!c->muet) printf("%ld\n", octets);
    return 1;
}
static int fait_csplit(int ac, char **av)
{
    static const char *u = "csplit [-ks] [-f prefixe] [-n chiffres] fichier argument...";
    struct csplit c = { .prefixe = "xx", .chiffres = 2 };
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'k') c.garde = 1;
            else if (*o == 's') c.muet = 1;
            else if (*o == 'f' || *o == 'n') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'f') c.prefixe = v; else c.chiffres = atoi(v);
                break;
            } else return usage(u);
        }
    }
    if (ac - i < 2 || c.chiffres < 1 || c.chiffres > 9) return usage(u);
    char *un[1] = { av[i++] };
    lit_tout(&c.t, 1, un, 0);
    if (erreur) return erreur;
    int debut = 0, faux = 0;            /* debut : premiere ligne pas encore ecrite */
    int depuis = 0;                     /* la recherche d'un motif commence apres la ligne courante */
    for (; i < ac && !faux; i++) {
        const char *a = av[i];
        long fois = 1;
        if (i + 1 < ac && av[i + 1][0] == '{') { char *f; long r = strtol(av[i + 1] + 1, &f, 10); if (*f != '}' || r < 0) { faux = 1; break; } fois += r; }
        regex_t re; int motif = *a == '/' || *a == '%'; long decalage = 0, numero = 0;
        if (motif) {
            char e[1024], *fin = strrchr(a + 1, *a);
            if (!fin || fin - a - 1 >= (long)sizeof e) { faux = 1; break; }
            memcpy(e, a + 1, fin - a - 1); e[fin - a - 1] = 0;
            if (fin[1]) decalage = atol(fin + 1);
            if (regcomp(&re, e, REG_NOSUB)) { faux = 1; break; }
        } else if ((numero = atol(a)) <= 0) { faux = 1; break; }
        for (long k = 1; k <= fois && !faux; k++) {
            long coupe;
            if (motif) {
                int l = depuis;
                while (l < c.t.n && regexec(&re, c.t.v[l], 0, 0, 0)) l++;
                coupe = l < c.t.n ? l + decalage : -1;
                depuis = l + 1;
            } else coupe = numero * k - 1;
            if (coupe < debut || coupe > c.t.n || (!motif && coupe >= c.t.n)) { dprintf(2, "csplit: %s : hors du fichier\n", a); faux = 1; break; }
            if (*a != '%' && !csplit_piece(&c, debut, coupe)) faux = 1;
            debut = coupe;
            if (!motif) depuis = coupe + 1;
        }
        if (motif) regfree(&re);
        if (i + 1 < ac && av[i + 1][0] == '{') i++;
    }
    if (!faux && !csplit_piece(&c, debut, c.t.n)) faux = 1;
    if (faux && !c.garde) while (c.nb) {
        char nom[PATH_MAX];
        snprintf(nom, sizeof nom, "%s%0*d", c.prefixe, c.chiffres, --c.nb);
        unlink(nom);
    }
    return faux;
}
