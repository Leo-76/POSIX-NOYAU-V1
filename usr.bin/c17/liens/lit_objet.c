/* ---------- edition des liens ---------- */
typedef struct objet Objet;
typedef struct { Shdr h; unsigned char *p; unsigned long adresse; int vivante; Rela *rel; long nrel; } Section;
struct objet { const char *nom; int bibliotheque, ns; Section *s; Esym *sym; long nsym; const char *str; };
typedef struct global { const char *nom; Objet *o; Esym *e; struct global *s; } Global;
#define NGLOB 4096
static Global *globaux[NGLOB];
static Global *cherche_global(const char *n, int cree)
{
    unsigned h = hache(n) % NGLOB;
    for (Global *g = globaux[h]; g; g = g->s) if (!strcmp(g->nom, n)) return g;
    if (!cree) return NULL;
    Global *g = zalloc(sizeof *g);
    g->nom = n; g->s = globaux[h];
    return globaux[h] = g;
}
static Objet *lit_objet(const char *nom, unsigned char *d, size_t n, int bibliotheque)
{
    Ehdr *e = (void *)d;
    if (n < sizeof *e || memcmp(d, "\177ELF\2\1", 6) || e->type != 1 || e->machine != 62) erreur_en(nom, 0, "ce n'est pas un objet x86_64 relogeable");
    Objet *o = zalloc(sizeof *o);
    o->nom = nom; o->bibliotheque = bibliotheque; o->ns = e->shnum;
    o->s = zalloc(o->ns * sizeof *o->s);
    for (int i = 0; i < o->ns; i++) {
        o->s[i].h = *(Shdr *)(d + e->shoff + i * sizeof(Shdr));
        if (o->s[i].h.type != 8) o->s[i].p = d + o->s[i].h.offset;
    }
    for (int i = 0; i < o->ns; i++) {
        Section *s = &o->s[i];
        if (s->h.type == 4) { o->s[s->h.info].rel = (void *)s->p; o->s[s->h.info].nrel = s->h.size / sizeof(Rela); }
        if (s->h.type == 2) { o->sym = (void *)s->p; o->nsym = s->h.size / sizeof(Esym); o->str = (char *)o->s[s->h.link].p; }
    }
    for (long i = 1; i < o->nsym; i++) {
        Esym *x = &o->sym[i];
        if (!(x->info >> 4) || !x->shndx) continue;
        if (x->shndx == 0xfff2) erreur_en(nom, 0, "symbole commun non gere : compiler avec -fno-common");
        Global *g = cherche_global(o->str + x->name, 1);
        int faible = x->info >> 4 == 2, ancien_faible = g->e && g->e->info >> 4 == 2;
        /* un fichier de l'utilisateur l'emporte sur la bibliotheque, une definition forte sur une faible */
        if (!g->e || (g->o->bibliotheque && !bibliotheque) || (ancien_faible && !faible && g->o->bibliotheque == bibliotheque)) g->o = o, g->e = x;
        else if (!bibliotheque && !g->o->bibliotheque && !faible && !ancien_faible) erreur_en(nom, 0, "definition multiple de %s", o->str + x->name);
    }
    return o;
}
