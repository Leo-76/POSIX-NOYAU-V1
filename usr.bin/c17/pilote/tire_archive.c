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
        { "__c17__", "1" }, { "__WINT_TYPE__", "unsigned int" }, { "__SIZE_TYPE__", "unsigned long" }, { "__WCHAR_TYPE__", "int" }, { "__WCHAR_MAX__", "2147483647" }, { "__INT_MAX__", "2147483647" }, { "__ATOMIC_RELAXED", "0" }, { "__ATOMIC_CONSUME", "1" }, { "__ATOMIC_ACQUIRE", "2" }, { "__ATOMIC_RELEASE", "3" }, { "__ATOMIC_ACQ_REL", "4" }, { "__ATOMIC_SEQ_CST", "5" }, { "__STDC_NO_COMPLEX__", "1" }, { "__STDC_NO_THREADS__", "1" },
        /* ce que <float.h> attend du compilateur */
        { "__FLT_RADIX__", "2" }, { "__FLT_EVAL_METHOD__", "0" }, { "__DECIMAL_DIG__", "21" },
        { "__FLT_MANT_DIG__", "24" }, { "__FLT_DIG__", "6" }, { "__FLT_DECIMAL_DIG__", "9" }, { "__FLT_MIN_EXP__", "(-125)" }, { "__FLT_MIN_10_EXP__", "(-37)" },
        { "__FLT_MAX_EXP__", "128" }, { "__FLT_MAX_10_EXP__", "38" }, { "__FLT_MAX__", "3.40282346638528859812e+38F" }, { "__FLT_MIN__", "1.17549435082228750797e-38F" },
        { "__FLT_DENORM_MIN__", "1.40129846432481707092e-45F" }, { "__FLT_EPSILON__", "1.19209289550781250000e-7F" },
        { "__DBL_MANT_DIG__", "53" }, { "__DBL_DIG__", "15" }, { "__DBL_DECIMAL_DIG__", "17" }, { "__DBL_MIN_EXP__", "(-1021)" }, { "__DBL_MIN_10_EXP__", "(-307)" },
        { "__DBL_MAX_EXP__", "1024" }, { "__DBL_MAX_10_EXP__", "308" }, { "__DBL_MAX__", "1.79769313486231570815e+308" }, { "__DBL_MIN__", "2.22507385850720138309e-308" },
        { "__DBL_DENORM_MIN__", "4.94065645841246544177e-324" }, { "__DBL_EPSILON__", "2.22044604925031308085e-16" },
        { "__LDBL_MANT_DIG__", "64" }, { "__LDBL_DIG__", "18" }, { "__LDBL_DECIMAL_DIG__", "21" }, { "__LDBL_MIN_EXP__", "(-16381)" }, { "__LDBL_MIN_10_EXP__", "(-4931)" },
        { "__LDBL_MAX_EXP__", "16384" }, { "__LDBL_MAX_10_EXP__", "4932" }, { "__LDBL_MAX__", "1.18973149535723176502e+4932L" }, { "__LDBL_MIN__", "3.36210314311209350626e-4932L" },
        { "__LDBL_DENORM_MIN__", "3.64519953188247460253e-4951L" }, { "__LDBL_EPSILON__", "1.08420217248550443401e-19L" } };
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
