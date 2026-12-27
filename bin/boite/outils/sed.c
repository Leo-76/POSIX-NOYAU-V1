/* sed : adresses (numero, $, /motif/, intervalle, !) et commandes s d p q = y a i c n */
struct adresse { int genre; long n; regex_t r; };              /* 0 aucune, 1 ligne, 2 derniere, 3 motif */
struct ordre { struct adresse a, b; int nie, actif, commande, global, imprime, quel; regex_t r; char *texte; };
static const char *lit_partie(const char *p, char sep, char *d, int max, int remplacement)
{
    int n = 0;
    while (*p && *p != sep && n < max - 2) {
        if (*p == '\\' && p[1]) {
            if (p[1] == sep) { d[n++] = sep; p += 2; continue; }
            if (p[1] == 'n' && !remplacement) { d[n++] = '\n'; p += 2; continue; }
            d[n++] = *p++;
        }
        d[n++] = *p++;
    }
    d[n] = 0;
    return *p == sep ? p + 1 : NULL;
}
static const char *lit_adresse(const char *p, struct adresse *a, int drapeaux)
{
    if (isdigit(*p)) { char *f; a->genre = 1; a->n = strtol(p, &f, 10); return f; }
    if (*p == '$') { a->genre = 2; return p + 1; }
    if (*p == '/') {
        char m[256]; p = lit_partie(p + 1, '/', m, sizeof m, 0);
        if (!p || regcomp(&a->r, m, drapeaux)) return NULL;
        a->genre = 3;
    }
    return p;
}
static int correspond(struct adresse *a, const char *l, long n, int dernier)
{
    regmatch_t m;
    return a->genre == 1 ? n == a->n : a->genre == 2 ? dernier : a->genre == 3 ? !regexec(&a->r, l, 1, &m, 0) : 1;
}
static void ajoute_c(char **d, size_t *n, size_t *cap, const char *s, size_t l)
{
    if (*n + l + 1 > *cap) { *cap = (*n + l) * 2 + 64; *d = realloc(*d, *cap); if (!*d) exit(2); }
    memcpy(*d + *n, s, l); *n += l; (*d)[*n] = 0;
}
static int substitue(struct ordre *o, char **ligne, size_t *cap)
{
    char *s = *ligne, *d = NULL; size_t n = 0, c = 0; regmatch_t m[10]; int vu = 0, fait = 0, eflags = 0;
    ajoute_c(&d, &n, &c, "", 0);
    char *p = s;
    while (!regexec(&o->r, p, 10, m, eflags)) {
        vu++;
        int remplace = o->global ? vu >= o->quel : vu == o->quel;
        ajoute_c(&d, &n, &c, p, m[0].rm_so);
        if (remplace) {
            fait = 1;
            for (const char *t = o->texte; *t; t++) {
                int g = -1;
                if (*t == '&') g = 0;
                else if (*t == '\\' && t[1] >= '0' && t[1] <= '9') g = *++t - '0';
                else if (*t == '\\' && t[1]) { t++; char x = *t == 'n' ? '\n' : *t == 't' ? '\t' : *t; ajoute_c(&d, &n, &c, &x, 1); continue; }
                if (g < 0) ajoute_c(&d, &n, &c, t, 1); else if (m[g].rm_so >= 0) ajoute_c(&d, &n, &c, p + m[g].rm_so, m[g].rm_eo - m[g].rm_so);
            }
        } else ajoute_c(&d, &n, &c, p + m[0].rm_so, m[0].rm_eo - m[0].rm_so);
        if (m[0].rm_eo == m[0].rm_so) { if (!p[m[0].rm_eo]) { p += m[0].rm_eo; break; } ajoute_c(&d, &n, &c, p + m[0].rm_eo, 1); p += m[0].rm_eo + 1; }
        else p += m[0].rm_eo;
        eflags = REG_NOTBOL;
        if (remplace && !o->global) break;
        if (!*p) break;
    }
    ajoute_c(&d, &n, &c, p, strlen(p));
    free(s); *ligne = d; *cap = c;
    return fait;
}
static int fait_sed(int ac, char **av)
{
    static struct ordre ordres[64]; int no = 0, muet = 0, drapeaux = 0, i = 1; static char script[4096];
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-n")) muet = 1;
        else if (!strcmp(av[i], "-E") || !strcmp(av[i], "-r")) drapeaux = REG_EXTENDED;
        else if (!strcmp(av[i], "-e") && i + 1 < ac) { strcat(script, av[++i]); strcat(script, "\n"); }
        else { dprintf(2, "sed: option non prise en charge\n"); return 2; }
    }
    if (!*script) { if (i >= ac) { dprintf(2, "usage: sed [-nE] script [fichier...]\n"); return 2; } snprintf(script, sizeof script, "%s\n", av[i++]); }
    for (const char *p = script; *p && no < 64;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == ';') p++;
        if (!*p) break;
        struct ordre *o = &ordres[no];
        if (!(p = lit_adresse(p, &o->a, drapeaux))) goto faux;
        if (*p == ',') { if (!(p = lit_adresse(p + 1, &o->b, drapeaux))) goto faux; }
        while (*p == ' ') p++;
        if (*p == '!') { o->nie = 1; p++; while (*p == ' ') p++; }
        o->commande = *p ? *p++ : 0; o->quel = 1;
        if (o->commande == 's' || o->commande == 'y') {
            char sep = *p++, m[512], r[512];
            if (!sep || !(p = lit_partie(p, sep, m, sizeof m, o->commande == 'y')) || !(p = lit_partie(p, sep, r, sizeof r, 1))) goto faux;
            o->texte = strdup(r);
            if (o->commande == 'y') { if (strlen(m) != strlen(r)) goto faux; struct ordre *x = o; x->r.__noeuds = strdup(m); }
            else {
                int d = drapeaux;
                for (; *p && *p != ';' && *p != '\n' && *p != ' '; p++) {
                    if (*p == 'g') o->global = 1; else if (*p == 'p') o->imprime = 1; else if (*p == 'i') d |= REG_ICASE;
                    else if (isdigit(*p)) { char *f; o->quel = strtol(p, &f, 10); p = f - 1; } else goto faux;
                }
                if (regcomp(&o->r, m, d)) goto faux;
            }
        } else if (o->commande && strchr("aic", o->commande)) {
            if (*p == '\\') p++;
            while (*p == ' ' || *p == '\n') p++;
            const char *f = strchr(p, '\n'); size_t l = f ? (size_t)(f - p) : strlen(p);
            o->texte = calloc(1, l + 1); memcpy(o->texte, p, l); p += l;
        } else if (!o->commande || !strchr("dpq=n", o->commande)) goto faux;
        no++;
    }
    char *l = NULL, *apres = NULL; size_t cap = 0, cap2 = 0; long n = 0;
    FILE *f = NULL; int encore = 0;
#define SUIVANTE(d, c) ({ int ok_ = 0; for (;;) { if (!f) { if (i > ac || (i == ac && n_fichiers)) break; f = ouvre(i < ac ? av[i] : NULL); i++; n_fichiers = 1; if (!f) continue; } if (ligne_de(f, d, c)) { ok_ = 1; break; } ferme(f); f = NULL; if (i >= ac) break; } ok_; })
    int n_fichiers = 0;
    encore = SUIVANTE(&apres, &cap2);
    while (encore) {
        { char *t = l; l = apres; apres = t; size_t c = cap; cap = cap2; cap2 = c; }
        encore = SUIVANTE(&apres, &cap2);
        n++;
        int efface = 0, fin = 0; const char *ajout = NULL;
        for (int k = 0; k < no && !efface && !fin; k++) {
            struct ordre *o = &ordres[k];
            int ok;
            if (!o->b.genre) ok = correspond(&o->a, l, n, !encore);
            else if (o->actif) { ok = 1; if (o->b.genre == 1 ? n >= o->b.n : correspond(&o->b, l, n, !encore)) o->actif = 0; }
            else { ok = correspond(&o->a, l, n, !encore); if (ok && !(o->b.genre == 1 && o->b.n <= n)) o->actif = 1; }
            if (ok == o->nie) continue;
            switch (o->commande) {
            case 's': if (substitue(o, &l, &cap) && o->imprime) puts(l); break;
            case 'y': for (char *p = l; *p; p++) { const char *q = strchr(o->r.__noeuds, *p); if (q) *p = o->texte[q - (char *)o->r.__noeuds]; } break;
            case 'd': efface = 1; break;
            case 'p': puts(l); break;
            case '=': printf("%ld\n", n); break;
            case 'q': fin = 1; break;
            case 'a': ajout = o->texte; break;
            case 'i': puts(o->texte); break;
            case 'c': efface = 1; if (!o->actif) puts(o->texte); break;
            case 'n':
                if (!encore) { fin = 1; break; }
                if (!muet) puts(l);
                { char *t = l; l = apres; apres = t; size_t c = cap; cap = cap2; cap2 = c; }
                encore = SUIVANTE(&apres, &cap2);
                n++;
                break;
            }
        }
        if (!efface && !muet) puts(l);
        if (ajout) puts(ajout);
        if (fin) break;
    }
    return erreur;
faux:
    dprintf(2, "sed: script incorrect\n");
    return 2;
}
