static unsigned long ternaire(struct expr *e)
{
    if (++e->prof > 100) { e->faux = 1; return 0; }
    unsigned long c = binaire(e, 0), r = c;
    blancs(e);
    if (*e->p == '?' && !e->faux) {
        e->p++;
        unsigned long a = ternaire(e); blancs(e);
        if (*e->p != ':') { e->faux = 1; return 0; }
        e->p++;
        unsigned long b = ternaire(e);
        r = c ? a : b;
    }
    e->prof--;
    return r;
}
static unsigned long indice(const struct catalogue *c, unsigned long n)
{
    if (c->pluriel) {
        struct expr e = { c->pluriel, n };
        unsigned long v = ternaire(&e);
        if (!e.faux && v < c->npl) return v;
    }
    return n != 1;
}

static const char *variable(const char *nom) { const char *v = getenv(nom); return v && *v ? v : NULL; }
static struct catalogue *trouve(const char *dom, int categorie)
{
    const char *cat = categorie == LC_CTYPE ? "LC_CTYPE" : categorie == LC_NUMERIC ? "LC_NUMERIC" : categorie == LC_TIME ? "LC_TIME" :
                      categorie == LC_COLLATE ? "LC_COLLATE" : categorie == LC_MONETARY ? "LC_MONETARY" : "LC_MESSAGES";
    /* le nom vient de l'environnement : setlocale ne connait ici que C et POSIX */
    const char *loc = variable("LC_ALL");
    if (!loc) loc = variable(cat);
    if (!loc) loc = variable("LANG");
    if (!loc || !strcmp(loc, "C") || !strcmp(loc, "POSIX")) return NULL;
    const char *liste = variable("LANGUAGE");
    if (!liste) liste = loc;
    struct liaison *l = liaison_de(dom, 0);
    const char *dossier = l && l->dossier ? l->dossier : DOSSIER;
    while (*liste) {
        size_t n = strcspn(liste, ":");
        char nom[64];
        if (n && n < sizeof nom) {
            memcpy(nom, liste, n); nom[n] = 0;
            /* fr_FR.UTF-8, puis fr_FR, puis fr */
            for (int k = 0; k < 3 && !strchr(nom, '/'); k++) {
                char chemin[PATH_MAX];
                if (snprintf(chemin, sizeof chemin, "%s/%s/%s/%s.mo", dossier, nom, cat, dom) < (int)sizeof chemin) {
                    struct catalogue *c = charge(chemin);
                    if (c) return c;
                }
                char *x = k ? strchr(nom, '_') : strpbrk(nom, ".@");
                if (x) *x = 0;
            }
        }
        liste += n + (liste[n] == ':');
    }
    return NULL;
}
