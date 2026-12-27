static int porte_le_nom(const char *noms, const char *n)
{
    size_t l = strlen(n);
    for (const char *p = noms; ; p++) {
        if (!strncmp(p, n, l) && (p[l] == '|' || !p[l])) return 1;
        if (!(p = strchr(p, '|'))) return 0;
    }
}
/* format compile : "NTI1", les noms, puis pour chaque capacite son type, son nom et sa valeur, termines par des nuls */
TERMINAL *__ti_lit_compile(const char *ch)
{
    int f = open(ch, O_RDONLY);
    if (f < 0) return NULL;
    static char b[8192];
    ssize_t n = read(f, b, sizeof b - 1);
    close(f);
    if (n < 6 || memcmp(b, "NTI1", 4) || b[n - 1]) return NULL;
    TERMINAL *t = calloc(1, sizeof *t);
    if (!t) return NULL;
    char *p = b + 4, *fin = b + n;
    t->noms = strdup(p); t->fd = 1; p += strlen(p) + 1;
    while (p < fin) {
        char type = *p++, *c = p;
        if (p >= fin) break;
        p += strlen(p) + 1;
        if (p >= fin) break;
        ajoute(t, type, c, p); p += strlen(p) + 1;
    }
    return t;
}
