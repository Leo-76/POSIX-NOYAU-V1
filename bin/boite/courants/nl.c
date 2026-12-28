/* nl [-b type] [-f type] [-h type] [-d cc] [-i pas] [-l n] [-n ln|rn|rz] [-p] [-s sep] [-v debut] [-w largeur] [fichier] */
struct style { int type; regex_t e; };     /* a toutes, t non vides, n aucune, p celles que e decrit */
static int lit_style(const char *t, struct style *s)
{
    s->type = *t;
    if (*t == 'p') return regcomp(&s->e, t + 1, REG_NOSUB) ? -1 : 0;
    return *t && strchr("atn", *t) && !t[1] ? 0 : -1;
}
static int fait_nl(int ac, char **av)
{
    static const char *u = "nl [-p] [-b|-f|-h a|t|n|pexpr] [-d cc] [-i pas] [-l n] [-n ln|rn|rz] [-s sep] [-v debut] [-w largeur] [fichier]";
    struct style zone[3] = { { 'n' }, { 't' }, { 'n' } };        /* en-tete, corps, pied */
    char delim[3] = "\\:", forme = 'r', zeros = 0;
    const char *sep = "\t";
    long pas = 1, depart = 1, groupe = 1, largeur = 6;
    int i = 1, continu = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            char l = *o, *v, *fin;
            if (l == 'p') { continu = 1; continue; }
            if (!strchr("bfhdilnsvw", l) || !(v = valeur(o, &i, ac, av))) return usage(u);
            if (l == 'b' || l == 'f' || l == 'h') { if (lit_style(v, &zone[l == 'h' ? 0 : l == 'b' ? 1 : 2])) return usage(u); }
            else if (l == 'd') { if (!*v) return usage(u); delim[0] = v[0]; if (v[1]) delim[1] = v[1]; }
            else if (l == 's') sep = v;
            else if (l == 'n') {
                if (!strcmp(v, "ln")) forme = 'l', zeros = 0; else if (!strcmp(v, "rn")) forme = 'r', zeros = 0;
                else if (!strcmp(v, "rz")) forme = 'r', zeros = 1; else return usage(u);
            } else {
                long n = strtol(v, &fin, 10);
                if (*fin || !*v) return usage(u);
                if (l == 'i') pas = n; else if (l == 'v') depart = n; else if (l == 'l') groupe = n; else largeur = n;
                if (largeur < 1 || largeur > 100 || groupe < 1) return usage(u);
            }
            break;
        }
    }
    if (ac - i > 1) return usage(u);
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    char *l = NULL; size_t cap = 0;
    long n = depart, vides = 0;
    int z = 1;
    while (ligne_de(f, &l, &cap)) {
        /* une ligne faite de delimiteurs ouvre une zone et sort vide */
        int k = 0;
        while (k < 3 && l[2 * k] == delim[0] && l[2 * k + 1] == delim[1]) k++;
        if (k && !l[2 * k]) {
            z = 3 - k;
            if (z == 0 && !continu) n = depart;
            vides = 0;
            putchar('\n');
            continue;
        }
        int oui = zone[z].type == 'a' || (zone[z].type == 't' && *l)
                  || (zone[z].type == 'p' && !regexec(&zone[z].e, l, 0, NULL, 0));
        if (zone[z].type == 'a' && !*l) oui = ++vides == groupe;
        if (oui || *l) vides = 0;
        if (oui) {
            if (forme == 'l') printf("%-*ld%s%s\n", (int)largeur, n, sep, l);
            else printf(zeros ? "%0*ld%s%s\n" : "%*ld%s%s\n", (int)largeur, n, sep, l);
            n += pas;
        } else printf("%*s%s\n", (int)(largeur + strlen(sep)), "", l);
    }
    ferme(f);
    return erreur;
}
