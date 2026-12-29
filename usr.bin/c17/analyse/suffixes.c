static Type *ajuste_parametre(Type *t)
{
    if (t->k == K_TABLEAU) return pointeur(t->base);
    if (t->k == K_FONCTION) return pointeur(t);
    return t;
}
static Type *suffixes(Type *t)
{
    if (accepte("[")) {
        while (accepte("static") || accepte("const") || accepte("restrict") || accepte("volatile")) { }
        long n = -1;
        Noeud *ne = NULL;
        if (!est(mot, "]")) {
            if (est(mot, "*") && est(mot->s, "]")) avance();
            else {
                Noeud *e = valeur(affectation());
                exige_entier(e);
                if (est_constante(e)) {
                    n = evalue(e, NULL);
                    if (n < 0) ERR_MOT(mot, "taille de tableau negative");
                } else {
                    if (!portee->s) ERR_MOT(mot, "tableau de taille variable hors d'une fonction");
                    n = 0; ne = converti(e, &t_long);
                }
            }
        }
        exige("]");
        Type *a = tableau(suffixes(t), n);
        if (ne) { a->ne = ne; a->var = 1; a->taille = 0; }
        return a;
    }
    if (accepte("(")) {
        Type *f = zalloc(sizeof *f);
        f->k = K_FONCTION; f->base = t; f->taille = f->align = 1;
        f->params = zalloc(64 * sizeof *f->params); f->noms = zalloc(64 * sizeof *f->noms); f->vars = zalloc(64 * sizeof *f->vars);
        if (accepte(")")) { f->ancien = 1; f->variadique = 1; return f; }
        if (est(mot, "void") && est(mot->s, ")")) { avance(); avance(); return f; }
        if (mot->genre == T_IDENT && !est_type(mot) && (est(mot->s, ",") || est(mot->s, ")"))) {
            /* definition a l'ancienne : les types suivent ; l'appelant ne voit aucun prototype */
            f->ancien = 1; f->variadique = 1;
            do {
                if (mot->genre != T_IDENT || f->nanciens >= 63) ERR_MOT(mot, "nom de parametre attendu");
                f->noms[f->nanciens++] = mot->t; avance();
            } while (accepte(","));
            exige(")");
            return f;
        }
        entre();
        do {
            if (accepte("...")) { f->variadique = 1; break; }
            if (!est_type(mot)) ERR_MOT(mot, "type de parametre attendu avant « %s »", mot->t);
            int s = 0;
            char *n = NULL;
            Type *pt = declarateur(specificateurs(&s), &n);
            accepte_attributs(NULL);
            if (f->nparams >= 63) ERR_MOT(mot, "trop de parametres");
            if (n) f->vars[f->nparams] = declare(n, ajuste_parametre(pt));          /* pour [n] dans la suite */
            f->noms[f->nparams] = n; f->params[f->nparams++] = ajuste_parametre(pt);
        } while (accepte(","));
        sort();
        exige(")");
        return f;
    }
    return t;
}
