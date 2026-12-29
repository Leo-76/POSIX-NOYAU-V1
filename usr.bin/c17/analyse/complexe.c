/* ---------- _Complex ----------
   un complexe est une structure de deux nombres (meme passage d'arguments que l'ABI, sauf le retour
   d'un long double _Complex dans st0 et st1) ; ses operations sont des appels a la bibliotheque */
static Type *complexe_de(Type *base)
{
    static Type *faits[3];
    int rang = base->taille == 4 ? 0 : base->taille == 8 ? 1 : 2;
    if (faits[rang]) return faits[rang];
    Type *t = zalloc(sizeof *t);
    Membre *re = zalloc(sizeof *re), *im = zalloc(sizeof *im);
    re->nom = "__re"; im->nom = "__im";
    re->type = im->type = base; im->offset = base->taille; re->s = im;
    t->k = K_STRUCT; t->taille = 2 * base->taille; t->align = base->align; t->complet = 1;
    t->membres = re; t->complexe = base;
    return faits[rang] = t;
}
static const char *const suffixe_de[] = { "cf", "z", "x" };
static int rang_de(Type *base) { return base->taille == 4 ? 0 : base->taille == 8 ? 1 : 2; }
/* appel d'une fonction de la bibliotheque, declaree au besoin */
static Noeud *aide(const char *nom, Type *rend, int n, Noeud **args)
{
    Portee *p = portee;
    while (p->s) p = p->s;
    Var *v = NULL;
    for (Var *x = p->vars; x && !v; x = x->s) if (!strcmp(x->nom, nom)) v = x;
    if (!v) {
        Type *f = zalloc(sizeof *f);
        f->k = K_FONCTION; f->base = rend; f->taille = f->align = 1;
        f->params = zalloc(4 * sizeof *f->params); f->nparams = n;
        for (int i = 0; i < n; i++) f->params[i] = args[i]->type;
        v = zalloc(sizeof *v);
        v->nom = copie(nom, strlen(nom)); v->type = f; v->sym = -1;
        v->s = p->vars; p->vars = v;
    }
    Noeud *cible = noeud(N_VAR);
    cible->var = v; cible->type = v->type;
    Noeud *adr = noeud(N_ADRESSE);
    adr->g = cible; adr->type = pointeur(v->type);
    Noeud *x = noeud(N_APPEL);
    x->g = adr; x->type = rend; x->val = n;
    for (int i = n - 1; i >= 0; i--) { args[i]->suite = x->args; x->args = args[i]; }
    return x;
}
static Noeud *fabrique_complexe(Type *t, Noeud *re, Noeud *im)
{
    char nom[24];
    snprintf(nom, sizeof nom, "__c17_%s", suffixe_de[rang_de(t->complexe)]);
    Noeud *a[2] = { converti(re, t->complexe), converti(im, t->complexe) };
    return aide(nom, t, 2, a);
}
static Noeud *partie_reelle(Noeud *n)
{
    Noeud *x = noeud(N_MEMBRE);
    x->g = n; x->membre = nu(n->type)->membres; x->type = x->membre->type;
    return x;
}
/* conversion dont un des deux types est complexe */
static Noeud *converti_complexe(Noeud *n, Type *t)
{
    Type *de = nu(n->type);
    t = nu(t);
    if (t->k == K_VOID) { Noeud *c = noeud(N_CONVERSION); c->g = n; c->type = t; return c; }
    if (t->complexe) {
        if (de == t) return n;
        if (!de->complexe) return fabrique_complexe(t, n, constante(0, &t_int));
        char nom[24];
        snprintf(nom, sizeof nom, "__c17_%s_de_%s", suffixe_de[rang_de(t->complexe)], suffixe_de[rang_de(de->complexe)]);
        return aide(nom, t, 1, &n);
    }
    if (t->k == K_BOOL) return converti(comparaison(N_NE, n, constante(0, &t_int), n->mot), t);
    if (!entier(t) && !reel(t)) ERR_MOT(n->mot, "conversion impossible d'un complexe");
    return converti(partie_reelle(n), t);
}
/* le type des reels d'un calcul : le plus large des deux, les entiers ne comptant pas */
static Type *reel_commun(Type *a, Type *b)
{
    Type *x = a->complexe ? a->complexe : reel(a) ? a : &t_float, *y = b->complexe ? b->complexe : reel(b) ? b : &t_float;
    return nu(x)->taille >= nu(y)->taille ? nu(x) : nu(y);
}
/* les float _Complex se calculent en double */
static Type *calcul_complexe(Type *a, Type *b)
{
    Type *r = reel_commun(a, b);
    return complexe_de(r->taille == 16 ? &t_ldouble : &t_double);
}
static Noeud *operation_complexe(int g, Noeud *a, Noeud *b, Mot *m)
{
    int op = g == N_ADD ? 0 : g == N_SUB ? 1 : g == N_MUL ? 2 : g == N_DIV ? 3 : -1;
    if (op < 0 || a->type->k == K_PTR || b->type->k == K_PTR) ERR_MOT(m, "operation impossible sur un complexe");
    Type *t = complexe_de(reel_commun(a->type, b->type)), *calcul = calcul_complexe(a->type, b->type);
    Noeud *x[3] = { converti(a, calcul), converti(b, calcul), constante(op, &t_int) };
    return converti(aide(calcul->complexe->taille == 16 ? "__c17_xop" : "__c17_zop", calcul, 3, x), t);
}
static Noeud *egalite_complexe(int g, Noeud *a, Noeud *b, Mot *m)
{
    if ((g != N_EQ && g != N_NE) || a->type->k == K_PTR || b->type->k == K_PTR) ERR_MOT(m, "les complexes ne se comparent que par == et !=");
    Type *calcul = calcul_complexe(a->type, b->type);
    Noeud *x[2] = { converti(a, calcul), converti(b, calcul) };
    Noeud *appel_ = aide(calcul->complexe->taille == 16 ? "__c17_xeg" : "__c17_zeg", &t_int, 2, x);
    if (g == N_EQ) return appel_;
    Noeud *n = noeud(N_NON);
    n->g = appel_; n->type = &t_int;
    return n;
}
static Noeud *oppose_complexe(Noeud *a)
{
    Type *t = a->type, *calcul = calcul_complexe(t, t);
    Noeud *x[3] = { converti(a, calcul), converti(constante(0, &t_int), calcul), constante(4, &t_int) };
    return converti(aide(calcul->complexe->taille == 16 ? "__c17_xop" : "__c17_zop", calcul, 3, x), t);
}
