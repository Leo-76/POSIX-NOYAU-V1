/* lit un flux ligne a ligne, sans limite de longueur ; 0 a la fin */
static int ligne_de(FILE *f, char **l, size_t *cap)
{
    size_t n = 0; int c;
    while ((c = fgetc(f)) != EOF) {
        if (n + 2 > *cap) { *cap = *cap * 2 + 128; *l = realloc(*l, *cap); if (!*l) exit(2); }
        if (c == '\n') break;
        (*l)[n++] = c;
    }
    if (c == EOF && !n) return 0;
    if (n + 2 > *cap) { *cap = n + 2; *l = realloc(*l, *cap); }
    (*l)[n] = 0;
    return 1;
}
static FILE *ouvre(const char *nom)
{
    if (!nom || !strcmp(nom, "-")) return stdin;
    FILE *f = fopen(nom, "r");
    if (!f) echec(nom);
    return f;
}
static void ferme(FILE *f) { if (f && f != stdin) fclose(f); }
struct lignes { char **v; int n, cap; };
static void lit_tout(struct lignes *t, int ac, char **av, int i)
{
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (t->n == t->cap) { t->cap = t->cap * 2 + 64; t->v = realloc(t->v, t->cap * sizeof *t->v); if (!t->v) exit(2); }
            t->v[t->n++] = strdup(l);
        }
        ferme(f);
    } while (++i < ac);
}

/* ---------- sort, uniq, comm ---------- */
/* sort [-m] [-o sortie] [-bdfinru] [-t c] [-k cle]... [fichier...] ; sort -c|-C [...] [fichier]
   cle : champ[.car][bdfinr][,champ[.car][bdfinr]] */
struct cle_tri { int c1, p1, c2, p2, b1, b2, d, f, i, n, r; };
static struct cle_tri cles_tri[16], globale;
static int n_cles, tri_sep = -1, tri_unique;
static int blanc_tri(char c) { return c == ' ' || c == '\t'; }
/* debut du champ k (a partir de 1) ; sans -t, les blancs de tete font partie du champ */
static const char *champ_debut(const char *s, int k)
{
    for (int j = 1; j < k && *s; j++) {
        if (tri_sep >= 0) { while (*s && *s != tri_sep) s++; if (*s) s++; }
        else { while (blanc_tri(*s)) s++; while (*s && !blanc_tri(*s)) s++; }
    }
    return s;
}
static const char *champ_fin(const char *s)
{
    if (tri_sep >= 0) { while (*s && *s != tri_sep) s++; }
    else { while (blanc_tri(*s)) s++; while (*s && !blanc_tri(*s)) s++; }
    return s;
}
static void bornes(const struct cle_tri *k, const char *s, const char **d, const char **f)
{
    const char *fin = s + strlen(s), *a = champ_debut(s, k->c1), *b = fin;
    if (k->b1) while (blanc_tri(*a)) a++;
    for (int j = 1; j < k->p1 && *a; j++) a++;
    if (k->c2) {
        b = champ_debut(s, k->c2);
        if (!k->p2) b = champ_fin(b);
        else { if (k->b2) while (blanc_tri(*b)) b++; for (int j = 0; j < k->p2 && *b; j++) b++; }
    }
    *d = a; *f = b > a ? b : a;
}
/* nombres decimaux de longueur quelconque */
static int compare_nombres(const char *a, const char *af, const char *b, const char *bf)
{
    const char *x[2] = { a, b }, *l[2] = { af, bf }, *e[2], *ee[2], *q[2], *qf[2];
    int signe[2];
    for (int k = 0; k < 2; k++) {
        const char *p = x[k];
        while (p < l[k] && blanc_tri(*p)) p++;
        signe[k] = 1;
        if (p < l[k] && *p == '-') signe[k] = -1, p++;
        while (p < l[k] && *p == '0') p++;
        e[k] = p; while (p < l[k] && isdigit(*p)) p++; ee[k] = p;
        if (p < l[k] && *p == '.') p++;
        q[k] = p; while (p < l[k] && isdigit(*p)) p++;
        while (p > q[k] && p[-1] == '0') p--;
        qf[k] = p;
        if (ee[k] == e[k] && qf[k] == q[k]) signe[k] = 0;
    }
    if (signe[0] != signe[1]) return signe[0] < signe[1] ? -1 : 1;
    long la = ee[0] - e[0], lb = ee[1] - e[1];
    int r = la != lb ? (la < lb ? -1 : 1) : memcmp(e[0], e[1], la);
    if (!r) {
        long ma = qf[0] - q[0], mb = qf[1] - q[1];
        r = memcmp(q[0], q[1], ma < mb ? ma : mb);
        if (!r) r = ma < mb ? -1 : ma > mb;
    }
    return (r < 0 ? -1 : r > 0) * signe[0];
}
static int tri_locale;                  /* LC_COLLATE autre que POSIX */
static void tri_extrait(const struct cle_tri *k, const char *a, const char *af, char *d, size_t cap)
{
    size_t n = 0;
    for (; a < af && n < cap - 1; a++) {
        if ((k->d && !blanc_tri(*a) && !isalnum((unsigned char)*a)) || (k->i && !isprint((unsigned char)*a))) continue;
        d[n++] = k->f ? toupper((unsigned char)*a) : *a;
    }
    d[n] = 0;
}
static int compare_texte(const struct cle_tri *k, const char *a, const char *af, const char *b, const char *bf)
{
    if (tri_locale) {
        static char x[8192], y[8192];
        tri_extrait(k, a, af, x, sizeof x); tri_extrait(k, b, bf, y, sizeof y);
        int r = strcoll(x, y);
        return r < 0 ? -1 : r > 0;
    }
    for (;;) {
        while (a < af && ((k->d && !blanc_tri(*a) && !isalnum((unsigned char)*a)) || (k->i && !isprint((unsigned char)*a)))) a++;
        while (b < bf && ((k->d && !blanc_tri(*b) && !isalnum((unsigned char)*b)) || (k->i && !isprint((unsigned char)*b)))) b++;
        if (a >= af || b >= bf) return (a < af) - (b < bf);
        int x = (unsigned char)*a++, y = (unsigned char)*b++;
        if (k->f) x = toupper(x), y = toupper(y);
        if (x != y) return x < y ? -1 : 1;
    }
}
static int compare_cles(const char *a, const char *b)
{
    for (int j = 0; j < n_cles; j++) {
        const struct cle_tri *k = &cles_tri[j];
        const char *ad, *af, *bd, *bf;
        bornes(k, a, &ad, &af); bornes(k, b, &bd, &bf);
        int r = k->n ? compare_nombres(ad, af, bd, bf) : compare_texte(k, ad, af, bd, bf);
        if (r) return k->r ? -r : r;
    }
    return 0;
}
static int compare_tri(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int r = compare_cles(x, y);
    if (!r && !tri_unique) { r = strcoll(x, y); if (globale.r) r = -r; }
    return r;
}
static int options_cle(struct cle_tri *k, const char **p, int fin)
{
    int vu = 0;
    for (; **p && **p != ','; ++*p, vu = 1) switch (**p) {
        case 'b': if (fin) k->b2 = 1; else k->b1 = 1; break;
        case 'd': k->d = 1; break; case 'f': k->f = 1; break; case 'i': k->i = 1; break;
        case 'n': k->n = 1; break; case 'r': k->r = 1; break;
        default: return -1;
    }
    return vu;
}
static int lit_cle(const char *s)
{
    if (n_cles == 16) return -1;
    struct cle_tri *k = &cles_tri[n_cles++];
    char *f; k->c1 = strtol(s, &f, 10); k->p1 = 1;
    if (k->c1 < 1) return -1;
    if (*f == '.') k->p1 = strtol(f + 1, &f, 10);
    const char *p = f;
    int a = options_cle(k, &p, 0), b = 0;
    if (a < 0) return -1;
    if (*p == ',') {
        k->c2 = strtol(p + 1, &f, 10);
        if (k->c2 < 1) return -1;
        if (*f == '.') k->p2 = strtol(f + 1, &f, 10);
        p = f; b = options_cle(k, &p, 1);
        if (b < 0) return -1;
    }
    /* une cle sans lettre herite des options generales */
    k->r = a || b ? k->r : -1;
    return *p ? -1 : 0;
}
static int fait_sort(int ac, char **av)
{
    tri_locale = strcmp(setlocale(LC_COLLATE, NULL), "C") != 0;
    int i = 1, verifie = 0; const char *sortie = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'n') globale.n = 1; else if (*p == 'r') globale.r = 1; else if (*p == 'f') globale.f = 1;
            else if (*p == 'b') globale.b1 = globale.b2 = 1; else if (*p == 'd') globale.d = 1; else if (*p == 'i') globale.i = 1;
            else if (*p == 'u') tri_unique = 1; else if (*p == 'm') ; else if (*p == 'c') verifie = 1; else if (*p == 'C') verifie = 2;
            else if (*p == 'k' || *p == 't' || *p == 'o') {
                const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!v || (*p == 'k' && lit_cle(v))) { dprintf(2, "sort: cle ou valeur incorrecte\n"); return 2; }
                if (*p == 't') tri_sep = (unsigned char)*v; else if (*p == 'o') sortie = v;
                break;
            } else { dprintf(2, "sort: -%c non pris en charge\n", *p); return 2; }
        }
    }
    for (int k = 0; k < n_cles; k++) if (cles_tri[k].r == -1) {
        struct cle_tri c = cles_tri[k];
        c.d = globale.d; c.f = globale.f; c.i = globale.i; c.n = globale.n; c.r = globale.r;
        c.b1 = globale.b1; c.b2 = globale.b2; cles_tri[k] = c;
    }
    if (!n_cles) { cles_tri[0] = globale; cles_tri[0].c1 = cles_tri[0].p1 = 1; n_cles = 1; }
    struct lignes t = { 0 };
    lit_tout(&t, ac, av, i);
    if (erreur) return 2;
    if (verifie) {
        for (int k = 1; k < t.n; k++) {
            int r = compare_tri(&t.v[k - 1], &t.v[k]);
            if (r > 0 || (tri_unique && !r)) { if (verifie == 1) dprintf(2, "sort: desordre : %s\n", t.v[k]); return 1; }
        }
        return 0;
    }
    qsort(t.v, t.n, sizeof *t.v, compare_tri);
    FILE *s = sortie ? fopen(sortie, "w") : stdout;
    if (!s) { echec(sortie); return 2; }
    for (int k = 0; k < t.n; k++) if (!tri_unique || !k || compare_cles(t.v[k - 1], t.v[k])) { fputs(t.v[k], s); fputc('\n', s); }
    fflush(s);
    return erreur;
}
