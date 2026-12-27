#ifndef BIBLIOTHEQUE
#define BIBLIOTHEQUE "/usr/lib/c17.o"
#endif

static unsigned char *lit_binaire(const char *nom, size_t *n)
{
    int f = open(nom, O_RDONLY);
    if (f < 0) { perror(nom); exit(1); }
    size_t cap = 65536, l = 0;
    unsigned char *b = malloc(cap);
    ssize_t k;
    while (b && (k = read(f, b + l, cap - l)) > 0) if ((l += k) == cap) b = realloc(b, cap *= 2);
    close(f);
    if (!b) { fputs("c17: memoire insuffisante\n", stderr); exit(1); }
    *n = l;
    return b;
}
static const char *defs[128];
static int ndefs;
static void prepare_macros(void)
{
    static const char *fixes[][2] = { { "__STDC__", "1" }, { "__STDC_VERSION__", "201710L" }, { "__STDC_HOSTED__", "1" }, { "__x86_64__", "1" }, { "__LP64__", "1" },
        { "__c17__", "1" }, { "__WINT_TYPE__", "unsigned int" }, { "__SIZE_TYPE__", "unsigned long" }, { "__WCHAR_TYPE__", "int" }, { "__WCHAR_MAX__", "2147483647" }, { "__INT_MAX__", "2147483647" }, { "__STDC_NO_ATOMICS__", "1" }, { "__STDC_NO_COMPLEX__", "1" }, { "__STDC_NO_THREADS__", "1" }, { "__STDC_NO_VLA__", "1" } };
    for (unsigned i = 0; i < sizeof fixes / sizeof *fixes; i++) definis_texte(fixes[i][0], fixes[i][1]);
    pose_macro("__LINE__")->special = 1;
    pose_macro("__FILE__")->special = 2;
    for (int i = 0; i < ndefs; i++) {
        const char *d = defs[i];
        if (d[0] == 'U') { retire_macro(d + 1); continue; }
        const char *e = strchr(d + 1, '=');
        definis_texte(e ? copie(d + 1, e - d - 1) : d + 1, e ? e + 1 : "1");
    }
}
/* prend dans une archive les membres qui definissent un symbole encore attendu */
static int tire_archive(const char *nom, Objet **objets, int no, int max)
{
    size_t n;
    unsigned char *d = lit_binaire(nom, &n);
    Archive a = { 0 };
    if (ar_decode(d, n, &a) <= 0) erreur_en(nom, 0, "archive illisible");
    char *pris = zalloc(a.n);
    for (int encore = 1; encore; ) {
        encore = 0;
        for (int k = 0; k < a.n; k++) {
            Membre_ar *m = &a.m[k];
            if (pris[k] || !elf_valide(m->d, m->taille) || ((Ehdr *)m->d)->type != 1) continue;
            Sortie noms = { 0 };
            unsigned nb = 0, cap = 0;
            unsigned long *ou = NULL;
            ar_symboles(m->d, m->taille, &noms, &nb, &ou, &cap, k);
            const char *x = (char *)noms.p;
            int utile = 0;
            for (unsigned i = 0; i < nb && !utile; i++, x += strlen(x) + 1) utile = reclame(objets, no, x);
            if (!utile) continue;
            if (no >= max) erreur_en(nom, 0, "trop d'objets");
            objets[no++] = lit_objet(m->nom, m->d, m->taille, 0);
            pris[k] = 1; encore = 1;
        }
    }
    return no;
}
