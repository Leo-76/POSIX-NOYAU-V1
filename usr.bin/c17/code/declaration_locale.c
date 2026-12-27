/* ---------- instructions ---------- */
static void place_locale(Var *v);
static Noeud *litteral_compose(Type *t)
{
    Var *v = zalloc(sizeof *v);
    v->type = t; v->sym = -1;
    Noeud *n;
    if (en_statique || !*nom_fonction) {
        char nom[32];
        snprintf(nom, sizeof nom, ".Ll%d", compteur++);
        v->nom = copie(nom, strlen(nom));
        v->sym = symbole(nom, SEC_AUCUNE, 0, 0, 0);
        emet_objet(v, v->nom, 0, 1);
        n = noeud(N_VAR);
    } else {
        v->nom = copie("", 0); v->local = 1;
        Noeud *init = noeud(N_INIT);
        init->var = v; init->args = initialiseur(v);
        place_locale(v);
        n = noeud(N_LITTERAL);
        n->g = init;
    }
    n->var = v; n->type = v->type;
    return n;
}
static Noeud *selon_courant;
static int dans_boucle;
static struct marque { char *nom; int lbl, posee; struct marque *s; } *marques;
static struct marque *marque(const char *n)
{
    for (struct marque *m = marques; m; m = m->s) if (!strcmp(m->nom, n)) return m;
    struct marque *m = zalloc(sizeof *m);
    m->nom = copie(n, strlen(n)); m->lbl = etiquette_neuve(); m->s = marques;
    return marques = m;
}
static Var *variable_locale(const char *nom, Type *t)
{
    Var *v = declare(nom, t);
    v->local = 1;
    return v;
}
static void place_locale(Var *v)
{
    int a = v->type->align < 8 ? 8 : v->type->align;
    cadre = (cadre + v->type->taille + a - 1) / a * a;
    v->offset = -cadre;
}
static Noeud *instruction(void);
static Noeud *declaration_locale(void)
{
    Noeud tete = { 0 }, *f = &tete;
    int stockage = 0;
    Type *base = specificateurs(&stockage);
    int premier = 1;
    while (!accepte(";")) {
        if (!premier) exige(",");
        premier = 0;
        char *nom = NULL;
        Type *t = declarateur(base, &nom);
        accepte_attributs(NULL);
        if (!nom) ERR_MOT(mot, "nom attendu");
        if (stockage & S_TYPEDEF) { Var *v = declare(nom, t); v->typedef_ = 1; continue; }
        if (t->k == K_FONCTION) { Var *v = declare(nom, t); v->sym = -1; continue; }
        if (stockage & S_EXTERN) { declare(nom, t); continue; }
        if (stockage & S_STATIC) {
            char n[300];
            snprintf(n, sizeof n, "%.200s.%d", nom, compteur++);
            Var *v = declare(nom, t);
            v->sym = symbole(n, SEC_AUCUNE, 0, 0, 0);
            emet_objet(v, n, 0, accepte("="));
            continue;
        }
        if (t->k == K_TABLEAU && t->n < 0 && !est(mot, "=")) ERR_MOT(mot, "les tableaux de taille variable ne sont pas compiles par c17");
        Var *v = variable_locale(nom, t);
        Noeud *elements = NULL;
        int init = accepte("=");
        if (init) elements = initialiseur(v);
        if (v->type->k == K_STRUCT && !v->type->complet) ERR_MOT(mot, "%s : type incomplet", nom);
        place_locale(v);
        if (init) {
            Noeud *n = noeud(N_INIT);
            n->var = v; n->args = elements;
            Noeud *e = noeud(I_EXPR);
            e->g = n;
            f = f->suite = e;
        }
    }
    Noeud *b = noeud(I_BLOC);
    b->init = tete.suite;
    return b;
}
