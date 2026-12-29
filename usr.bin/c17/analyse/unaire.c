static Noeud *dereference(Noeud *a, Mot *m)
{
    a = valeur(a);
    if (a->type->k != K_PTR) ERR_MOT(m, "on ne peut pas suivre ce qui n'est pas un pointeur");
    if (a->type->base->k == K_FONCTION) return a;
    Noeud *n = noeud(N_DEREF);
    n->g = a; n->type = a->type->base; n->mot = m;
    return n;
}
static Noeud *incremente(Noeud *a, int sens, int apres, Mot *m)
{
    modifiable(a);
    exige_scalaire(a);
    if (a->type->complexe) ERR_MOT(m, "++ et -- sont impossibles sur un complexe");
    long pas = sens * (a->type->k == K_PTR ? a->type->base->taille : 1);
    if (a->type->k == K_PTR && a->type->base->var) {          /* pas connu a l'execution */
        Noeud *n = noeud(N_COMPOSE);
        n->g = a; n->op = sens > 0 ? N_ADD : N_SUB; n->type = nu(a->type); n->c = constante(0, &t_long);
        n->d = taille_exp(a->type->base);
        if (!apres) return n;
        return binaire(sens > 0 ? N_SUB : N_ADD, n, taille_exp(a->type->base), n->type);
    }
    if (apres) { Noeud *n = noeud(N_POSTINC); n->g = a; n->val = pas; n->type = nu(a->type); return n; }
    Noeud *n = noeud(N_COMPOSE);
    Type *calcul = reel(a->type) ? nu(a->type) : &t_long;
    n->g = a; n->d = constante(pas, &t_long); n->op = N_ADD; n->type = nu(a->type); n->c = constante(0, calcul);
    if (reel(calcul)) n->d = converti(n->d, calcul);
    return n;
}
static Noeud *postfixes(Noeud *n)
{
    for (;;) {
        Mot *m = mot;
        if (accepte("[")) {
            Noeud *i = expression();
            exige("]");
            n = dereference(addition(n, i, 0, m), m);
        } else if (accepte("(")) n = appel(n);
        else if (accepte(".")) n = acces_membre(n, m);
        else if (accepte("->")) n = acces_membre(dereference(n, m), m);
        else if (accepte("++")) n = incremente(n, 1, 1, m);
        else if (accepte("--")) n = incremente(n, -1, 1, m);
        else return n;
    }
}
static Noeud *oppose_complexe(Noeud *a), *compose_complexe(int g, Noeud *a, Noeud *b, Mot *m);
static Noeud *unaire(void)
{
    while (accepte("__extension__")) { }
    Mot *m = mot;
    if (accepte("++")) return incremente(unaire(), 1, 0, m);
    if (accepte("--")) return incremente(unaire(), -1, 0, m);
    if (accepte("&")) {
        Noeud *a = conversion_exp();
        if (!(a->genre == N_VAR || a->genre == N_LITTERAL || a->genre == N_DEREF || a->genre == N_MEMBRE || (a->genre == N_ADRESSE && a->g->type->k == K_FONCTION))) ERR_MOT(m, "adresse d'une expression sans adresse");
        if (a->genre == N_ADRESSE) return a;
        if (champ(a)) ERR_MOT(m, "adresse d'un champ de bits");
        Noeud *n = noeud(N_ADRESSE);
        n->g = a; n->type = pointeur(a->type);
        return n;
    }
    if (accepte("*")) return dereference(conversion_exp(), m);
    if (accepte("+")) { Noeud *a = valeur(conversion_exp()); exige_scalaire(a); return converti(a, promu(a->type)); }
    if (accepte("-") || accepte("~")) {
        Noeud *a = valeur(conversion_exp());
        if (m->t[0] == '-') exige_scalaire(a); else exige_entier(a);
        if (a->type->k == K_PTR) ERR_MOT(m, "operation impossible sur un pointeur");
        if (a->type->complexe) return m->t[0] == '-' ? oppose_complexe(a) : a;
        Type *t = promu(a->type);
        Noeud *n = noeud(m->t[0] == '-' ? N_NEG : N_COMPL);
        n->g = converti(a, t); n->type = t;
        return n;
    }
    if (accepte("!")) {
        Noeud *a = valeur(conversion_exp());
        Noeud *n = noeud(N_NON);
        n->g = booleen(a); n->type = &t_int;
        return n;
    }
    return postfixes(primaire());
}
