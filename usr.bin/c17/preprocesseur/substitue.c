/* ---------- macros ---------- */
#define NMAC 1024
static Macro *macros[NMAC];
static unsigned hache(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static Macro *cherche_macro(const char *n)
{
    for (Macro *m = macros[hache(n) % NMAC]; m; m = m->s) if (!strcmp(m->nom, n)) return m;
    return NULL;
}
static void retire_macro(const char *n)
{
    for (Macro **p = &macros[hache(n) % NMAC]; *p; p = &(*p)->s) if (!strcmp((*p)->nom, n)) { *p = (*p)->s; return; }
}
static Macro *pose_macro(const char *n)
{
    retire_macro(n);
    Macro *m = zalloc(sizeof *m);
    m->nom = copie(n, strlen(n));
    unsigned h = hache(n) % NMAC;
    m->s = macros[h]; macros[h] = m;
    return m;
}
static void definis_texte(const char *nom, const char *valeur)
{
    Macro *m = pose_macro(nom);
    Mot *t = decoupe("<commande>", valeur), tete = { 0 }, *f = &tete;
    for (; t->genre != T_FIN; t = t->s) f = f->s = clone(t);
    m->corps = tete.s;
}

static int dans_cache(Cache *c, const char *n) { for (; c; c = c->s) if (!strcmp(c->nom, n)) return 1; return 0; }
static Cache *ajoute_cache(Cache *c, const char *n) { Cache *x = zalloc(sizeof *x); x->nom = n; x->s = c; return x; }

static char *texte_de(Mot *m, Mot *jusqua)          /* recolle des mots en une chaine */
{
    size_t n = 1;
    for (Mot *p = m; p != jusqua && p->genre != T_FIN; p = p->s) n += strlen(p->t) + 1;
    char *d = zalloc(n), *q = d;
    for (Mot *p = m; p != jusqua && p->genre != T_FIN; p = p->s) {
        if (p != m && p->blanc) *q++ = ' ';
        strcpy(q, p->t); q += strlen(p->t);
    }
    return d;
}
static Mot *chaine_de(Mot *arg, Mot *modele)
{
    char *s = texte_de(arg, NULL), *d = zalloc(2 * strlen(s) + 3), *q = d;
    *q++ = '"';
    for (char *p = s; *p; p++) { if (*p == '"' || *p == '\\') *q++ = '\\'; *q++ = *p; }
    *q++ = '"';
    return nouveau_mot(T_CHAINE, d, q - d, modele);
}
static Mot *colle(Mot *a, Mot *b)
{
    char *s = zalloc(strlen(a->t) + strlen(b->t) + 1);
    strcpy(s, a->t); strcat(s, b->t);
    Mot *m = decoupe(a->fichier, s);
    if (m->genre == T_FIN || m->s->genre != T_FIN) ERR_MOT(a, "## ne forme pas un mot : %s", s);
    Mot *c = clone(a);
    c->genre = m->genre; c->t = m->t;
    return c;
}
static Mot *expanse_liste(Mot *m);
static int rang_param(Macro *mc, Mot *m)
{
    if (m->genre != T_IDENT) return -1;
    for (int i = 0; i < mc->nparam; i++) if (!strcmp(mc->param[i], m->t)) return i;
    return -1;
}
/* le corps de la macro, arguments substitues ; les listes d'arguments finissent par T_FIN */
static Mot *substitue(Macro *mc, Mot **args, Mot *appel)
{
    Mot tete = { 0 }, *f = &tete;
    for (Mot *c = mc->corps; c; c = c->s) {
        int i;
        if (mc->fonction && est(c, "#") && c->s && (i = rang_param(mc, c->s)) >= 0) { f = f->s = chaine_de(args[i], c); c = c->s; continue; }
        if (est(c, "##") && c->s) {
            c = c->s;
            i = rang_param(mc, c);
            Mot *droite = i >= 0 ? args[i] : c;
            /* ", ## __VA_ARGS__" sans argument supprime la virgule */
            if (i >= 0 && mc->variadique && i == mc->nparam - 1 && f != &tete && est(f, ",")) {
                if (droite->genre == T_FIN) { Mot *p = &tete; while (p->s != f) p = p->s; f = p; f->s = NULL; }
                else for (Mot *a = droite; a->genre != T_FIN; a = a->s) f = f->s = clone(a);
                continue;
            }
            if (i >= 0 && droite->genre == T_FIN) continue;
            if (f == &tete) f = f->s = clone(droite);
            else {
                Mot *k = colle(f, droite);
                f->genre = k->genre; f->t = k->t;
            }
            if (i >= 0) for (Mot *a = droite->s; a->genre != T_FIN; a = a->s) f = f->s = clone(a);
            continue;
        }
        if ((i = rang_param(mc, c)) >= 0) {
            Mot *a = c->s && est(c->s, "##") ? args[i] : expanse_liste(args[i]);
            for (int premier = 1; a->genre != T_FIN; a = a->s, premier = 0) { f = f->s = clone(a); if (premier) f->blanc = c->blanc; }
            continue;
        }
        f = f->s = clone(c);
    }
    for (Mot *p = tete.s; p; p = p->s) { p->fichier = appel->fichier; p->ligne = appel->ligne; p->debut = 0; }
    return tete.s;
}
