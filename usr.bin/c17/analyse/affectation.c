static Noeud *postfixes(Noeud *n);
static Noeud *conversion_exp(void)
{
    if (est(mot, "(") && est_type(mot->s) && !(est(mot->s, "__extension__") && !est_type(mot->s->s))) {
        Mot *m = mot;
        avance();
        Type *t = nom_de_type();
        exige(")");
        if (est(mot, "{")) return postfixes(litteral_compose(t));
        Noeud *a = valeur(conversion_exp());
        t = nu(t);
        if (t->k != K_VOID) {
            if (!scalaire(t) && !t->complexe) ERR_MOT(m, "conversion impossible");
            exige_scalaire(a);
        }
        Noeud *c = converti(a, t);
        c->mot = m;
        return c;
    }
    return unaire();
}
static const struct { const char *op; int prio, genre; } operateurs[] = {
    { "*", 10, N_MUL }, { "/", 10, N_DIV }, { "%", 10, N_MOD }, { "+", 9, N_ADD }, { "-", 9, N_SUB }, { "<<", 8, N_DECG }, { ">>", 8, N_DECD },
    { "<", 7, N_LT }, { "<=", 7, N_LE }, { ">", 7, -N_LT }, { ">=", 7, -N_LE }, { "==", 6, N_EQ }, { "!=", 6, N_NE },
    { "&", 5, N_ET }, { "^", 4, N_XOR }, { "|", 3, N_OU }, { "&&", 2, N_ETLOG }, { "||", 1, N_OULOG },
};
static Noeud *binaires(int min)
{
    Noeud *a = conversion_exp();
    for (;;) {
        unsigned k = 0;
        if (mot->genre != T_PONCT) return a;
        while (k < sizeof operateurs / sizeof *operateurs && strcmp(mot->t, operateurs[k].op)) k++;
        if (k == sizeof operateurs / sizeof *operateurs || operateurs[k].prio < min) return a;
        Mot *m = mot;
        avance();
        Noeud *b = binaires(operateurs[k].prio + 1);
        int g = operateurs[k].genre, inverse = g < 0;
        if (inverse) g = -g;
        if (g == N_ADD || g == N_SUB) a = addition(a, b, g == N_SUB, m);
        else if (g >= N_EQ && g <= N_LE) a = inverse ? comparaison(g, b, a, m) : comparaison(g, a, b, m);
        else if (g == N_ETLOG || g == N_OULOG) {
            a = booleen(a); b = booleen(b);
            a = binaire(g, a, b, &t_int);
        } else a = arithmetique(g, a, b, m);
    }
}
static Noeud *conditionnelle(void)
{
    Noeud *c = binaires(1);
    Mot *m = mot;
    if (!accepte("?")) return c;
    c = booleen(c);
    Noeud *a = valeur(expression());
    exige(":");
    Noeud *b = valeur(conditionnelle());
    Type *t;
    if (a->type->k == K_VOID || b->type->k == K_VOID) t = &t_void;
    else if (a->type->complexe || b->type->complexe) t = commun(a->type, b->type, m);
    else if (a->type->k == K_STRUCT) t = a->type;
    else if (a->type->k == K_PTR) t = a->type->base->k == K_VOID && b->type->k == K_PTR ? b->type : a->type;
    else if (b->type->k == K_PTR) t = b->type;
    else t = commun(a->type, b->type, m);
    Noeud *n = noeud(N_COND);
    n->c = c; n->g = t->k == K_STRUCT && !t->complexe ? a : converti(a, t); n->d = t->k == K_STRUCT && !t->complexe ? b : converti(b, t); n->type = t;
    return n;
}
static Noeud *affectation(void)
{
    static const struct { const char *op; int genre; } comp[] = { { "+=", N_ADD }, { "-=", N_SUB }, { "*=", N_MUL }, { "/=", N_DIV }, { "%=", N_MOD },
        { "&=", N_ET }, { "|=", N_OU }, { "^=", N_XOR }, { "<<=", N_DECG }, { ">>=", N_DECD } };
    Noeud *a = conditionnelle();
    Mot *m = mot;
    if (accepte("=")) return affecte(a, affectation(), m);
    for (unsigned k = 0; k < sizeof comp / sizeof *comp; k++) if (est(mot, comp[k].op)) {
        avance();
        modifiable(a);
        Noeud *b = valeur(affectation());
        exige_scalaire(a); exige_scalaire(b);
        int g = comp[k].genre;
        if (a->type->complexe || b->type->complexe) return compose_complexe(g, a, b, m);
        Noeud *n = noeud(N_COMPOSE);
        n->g = a; n->op = g; n->type = nu(a->type); n->mot = m;
        Type *t;
        if (g == N_MOD || g == N_ET || g == N_OU || g == N_XOR || g == N_DECG || g == N_DECD) { exige_entier(a); exige_entier(b); }
        if (a->type->k == K_PTR) {
            if (g != N_ADD && g != N_SUB) ERR_MOT(m, "operation impossible sur un pointeur");
            exige_entier(b);
            t = &t_long;
            b = binaire(N_MUL, converti(b, t), taille_exp(a->type->base), t);
        } else if (g == N_DECG || g == N_DECD) t = promu(nu(a->type));
        else { t = commun(nu(a->type), b->type, m); b = converti(b, t); }
        n->d = b; n->c = constante(0, t);           /* n->c porte le type du calcul */
        return n;
    }
    return a;
}
