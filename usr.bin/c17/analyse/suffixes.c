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
        if (!est(mot, "]")) {
            if (est(mot, "*") && est(mot->s, "]")) avance();
            else {
                message_constante = "les tableaux de taille variable ne sont pas compiles par c17";
                n = constante_entiere();
                message_constante = "expression non constante";
                if (n < 0) ERR_MOT(mot, "taille de tableau negative");
            }
        }
        exige("]");
        return tableau(suffixes(t), n);
    }
    if (accepte("(")) {
        Type *f = zalloc(sizeof *f);
        f->k = K_FONCTION; f->base = t; f->taille = f->align = 1;
        f->params = zalloc(64 * sizeof *f->params); f->noms = zalloc(64 * sizeof *f->noms);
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
            f->noms[f->nparams] = n; f->params[f->nparams++] = ajuste_parametre(pt);
        } while (accepte(","));
        sort();
        exige(")");
        return f;
    }
    return t;
}
