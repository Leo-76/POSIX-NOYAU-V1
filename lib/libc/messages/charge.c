static unsigned long mot(const struct catalogue *c, size_t o)
{
    const unsigned char *p = (const unsigned char *)c->d + o;
    return o + 4 <= c->taille ? p[0] | p[1] << 8 | p[2] << 16 | (unsigned long)p[3] << 24 : 0;
}
/* chaine i de la table : terminee par un zero et entierement dans le fichier */
static const char *chaine(const struct catalogue *c, unsigned table, unsigned i, size_t *l)
{
    size_t n = mot(c, table + 8 * (size_t)i), o = mot(c, table + 8 * (size_t)i + 4);
    if (o >= c->taille || n >= c->taille - o || c->d[o + n]) return NULL;
    if (l) *l = n;
    return c->d + o;
}
static const char *cherche(const struct catalogue *c, const char *id, size_t *l)
{
    unsigned bas = 0, haut = c->n;
    while (bas < haut) {
        unsigned m = bas + (haut - bas) / 2;
        const char *o = chaine(c, c->orig, m, NULL);
        if (!o) return NULL;
        int r = strcmp(id, o);
        if (!r) return chaine(c, c->trad, m, l);
        if (r < 0) haut = m; else bas = m + 1;
    }
    return NULL;
}
static struct catalogue *charge(const char *chemin)
{
    for (struct catalogue *c = catalogues; c; c = c->suiv) if (!strcmp(c->chemin, chemin)) return c;
    struct stat s;
    int f = open(chemin, O_RDONLY);
    if (f < 0) return NULL;
    struct catalogue *c = calloc(1, sizeof *c);
    if (!c || fstat(f, &s) || s.st_size < 20 || s.st_size > 1 << 24 || !(c->d = malloc(s.st_size))) goto rate;
    for (c->taille = 0; c->taille < (size_t)s.st_size;) {
        ssize_t n = read(f, c->d + c->taille, s.st_size - c->taille);
        if (n <= 0) goto rate;
        c->taille += n;
    }
    if (mot(c, 0) != 0x950412de) goto rate;
    c->n = mot(c, 8); c->orig = mot(c, 12); c->trad = mot(c, 16);
    if (c->n > c->taille / 16 || !(c->chemin = strdup(chemin))) goto rate;
    close(f);
    c->npl = 2;
    const char *entete = cherche(c, "", NULL), *p = entete ? strstr(entete, "Plural-Forms:") : NULL;
    if (p) {
        const char *np = strstr(p, "nplurals="), *e = strstr(p, "plural=");
        if (np) c->npl = strtoul(np + 9, NULL, 10);
        if (e) {
            size_t n = strcspn(e + 7, ";\n");
            if ((c->pluriel = malloc(n + 1))) memcpy(c->pluriel, e + 7, n), c->pluriel[n] = 0;
        }
    }
    c->suiv = catalogues; catalogues = c;
    return c;
rate:
    if (c) free(c->d), free(c);
    close(f);
    return NULL;
}
