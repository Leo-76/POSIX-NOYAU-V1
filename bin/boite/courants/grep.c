/* ---------- grep ---------- */
/* grep [-E|-F] [-c|-l|-q] [-insvx] [-e motifs]... [-f fichier]... [motifs] [fichier...] :
   chaque ligne d'une liste de motifs est un motif */
struct motifs { char *texte[512]; regex_t re[512]; int n; };
static int ajoute_motifs(struct motifs *m, const char *liste)
{
    for (;;) {
        const char *f = strchr(liste, '\n');
        size_t l = f ? (size_t)(f - liste) : strlen(liste);
        if (m->n == 512) return -1;
        char *t = malloc(l + 1); memcpy(t, liste, l); t[l] = 0; m->texte[m->n++] = t;
        if (!f) return 0;
        liste = f + 1;
        if (!*liste) return 0;
    }
}
static int contient_fixe(const char *l, const char *m, int casse, int entiere)
{
    size_t n = strlen(m);
    if (entiere) return casse ? !strcasecmp(l, m) : !strcmp(l, m);
    if (!casse) return strstr(l, m) != NULL;
    if (!n) return 1;
    for (; *l; l++) if (!strncasecmp(l, m, n)) return 1;
    return 0;
}
static int fait_grep(int ac, char **av)
{
    static struct motifs m;
    int drapeaux = 0, v = 0, c = 0, n = 0, q = 0, liste = 0, fixe = 0, x = 0, muet = 0, donne = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'i') drapeaux |= REG_ICASE; else if (*p == 'E') drapeaux |= REG_EXTENDED; else if (*p == 'F') fixe = 1;
            else if (*p == 'v') v = 1; else if (*p == 'c') c = 1; else if (*p == 'n') n = 1; else if (*p == 'q') q = 1;
            else if (*p == 'l') liste = 1; else if (*p == 'x') x = 1; else if (*p == 's') muet = 1;
            else if (*p == 'e' || *p == 'f') {
                const char *val = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!val) { dprintf(2, "grep: valeur manquante\n"); return 2; }
                donne = 1;
                if (*p == 'e') { if (ajoute_motifs(&m, val)) goto trop; }
                else {
                    FILE *f = fopen(val, "r");
                    if (!f) { echec(val); return 2; }
                    char *l = NULL; size_t cap = 0;
                    while (ligne_de(f, &l, &cap)) if (ajoute_motifs(&m, l)) goto trop;
                    fclose(f);
                }
                break;
            }
            else { dprintf(2, "grep: -%c non pris en charge\n", *p); return 2; }
        }
    }
    if (!donne) {
        if (i >= ac) { dprintf(2, "usage: grep [-E|-F] [-c|-l|-q] [-insvx] [-e motif] [-f fichier] [motif] [fichier...]\n"); return 2; }
        if (ajoute_motifs(&m, av[i++])) goto trop;
    }
    if (!fixe) for (int k = 0; k < m.n; k++) if (regcomp(&m.re[k], m.texte[k], drapeaux)) { dprintf(2, "grep: motif incorrect\n"); return 2; }
    char *l = NULL; size_t cap = 0; int trouve = 0, plusieurs = ac - i > 1, rate = 0;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        FILE *f = !nom || !strcmp(nom, "-") ? stdin : fopen(nom, "r");
        if (!f) { rate = 1; if (!muet) echec(nom); continue; }
        long num = 0, nb = 0;
        while (ligne_de(f, &l, &cap)) {
            num++;
            int ok = 0;
            for (int k = 0; k < m.n && !ok; k++) {
                if (fixe) ok = contient_fixe(l, m.texte[k], drapeaux & REG_ICASE, x);
                else { regmatch_t r; ok = !regexec(&m.re[k], l, 1, &r, 0) && (!x || (r.rm_so == 0 && !l[r.rm_eo])); }
            }
            if (ok == v) continue;
            trouve = 1; nb++;
            if (q) return 0;
            if (liste) { puts(nom ? nom : "(entree)"); break; }
            if (c) continue;
            if (plusieurs) printf("%s:", nom);
            if (n) printf("%ld:", num);
            puts(l);
        }
        if (c && !liste) { if (plusieurs) printf("%s:", nom); printf("%ld\n", nb); }
        ferme(f);
    } while (++i < ac);
    return rate || erreur ? 2 : !trouve;
trop:
    dprintf(2, "grep: trop de motifs\n");
    return 2;
}
