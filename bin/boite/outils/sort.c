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
static int tri_n, tri_r, tri_f, tri_b, tri_champ, tri_sep;
static const char *cle(const char *s)
{
    for (int k = 1; k < tri_champ && *s; k++) {
        if (tri_sep) { while (*s && *s != tri_sep) s++; if (*s) s++; }
        else { while (isspace(*s)) s++; while (*s && !isspace(*s)) s++; }
    }
    if (tri_b || tri_n || tri_champ) while (*s == ' ' || *s == '\t') s++;
    return s;
}
static int compare_cles(const char *a, const char *b)
{
    const char *x = cle(a), *y = cle(b);
    if (tri_n) { long u = strtol(x, 0, 10), v = strtol(y, 0, 10); return u < v ? -1 : u > v; }
    if (tri_f) return strcasecmp(x, y);
    return strcmp(x, y);
}
static int compare_tri(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int r = compare_cles(x, y);
    if (!r) r = strcmp(x, y);
    return tri_r ? -r : r;
}
static int fait_sort(int ac, char **av)
{
    int unique = 0, i = 1; const char *sortie = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'n') tri_n = 1; else if (*p == 'r') tri_r = 1; else if (*p == 'f') tri_f = 1; else if (*p == 'b') tri_b = 1; else if (*p == 'u') unique = 1;
            else if (*p == 'k' || *p == 't' || *p == 'o') {
                const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : "";
                if (*p == 'k') tri_champ = atoi(v); else if (*p == 't') tri_sep = *v; else sortie = v;
                break;
            } else { dprintf(2, "sort: -%c non pris en charge\n", *p); return 2; }
        }
    }
    struct lignes t = { 0 };
    lit_tout(&t, ac, av, i);
    qsort(t.v, t.n, sizeof *t.v, compare_tri);
    FILE *s = sortie ? fopen(sortie, "w") : stdout;
    if (!s) { echec(sortie); return 2; }
    for (int k = 0; k < t.n; k++) if (!unique || !k || compare_cles(t.v[k - 1], t.v[k])) { fputs(t.v[k], s); fputc('\n', s); }
    fflush(s);
    return erreur;
}
