static Noeud *bloc(void)          /* "{" deja lu */
{
    Noeud tete = { 0 }, *f = &tete;
    entre();
    while (!accepte("}")) {
        if (mot->genre == T_FIN) ERR_MOT(mot, "« } » manquant");
        if (accepte("_Static_assert")) {
            exige("(");
            if (!constante_entiere()) ERR_MOT(mot, "assertion fausse");
            if (accepte(",")) avance();
            exige(")"); exige(";");
            continue;
        }
        f = f->suite = est_type(mot) && !est(mot->s, ":") ? declaration_locale() : instruction();
    }
    sort();
    Noeud *b = noeud(I_BLOC);
    b->init = tete.suite;
    return b;
}
static Noeud *condition_parentheses(void)
{
    exige("(");
    Noeud *c = booleen(expression());
    exige(")");
    return c;
}
static Noeud *instruction(void)
{
    Noeud *n;
    if (accepte("{")) return bloc();
    if (accepte(";")) return noeud(I_RIEN);
    if (accepte("if")) {
        n = noeud(I_SI);
        n->c = condition_parentheses();
        n->g = instruction();
        if (accepte("else")) n->d = instruction();
        return n;
    }
    if (accepte("while")) {
        n = noeud(I_POUR);
        n->c = condition_parentheses();
        dans_boucle++; n->g = instruction(); dans_boucle--;
        return n;
    }
    if (accepte("do")) {
        n = noeud(I_FAIRE);
        dans_boucle++; n->g = instruction(); dans_boucle--;
        exige("while");
        n->c = condition_parentheses();
        exige(";");
        return n;
    }
    if (accepte("for")) {
        n = noeud(I_POUR);
        exige("(");
        entre();
        if (est_type(mot)) n->init = declaration_locale();
        else if (!accepte(";")) { n->init = noeud(I_EXPR); n->init->g = expression(); exige(";"); }
        if (!est(mot, ";")) n->c = booleen(expression());
        exige(";");
        if (!est(mot, ")")) n->pas = expression();
        exige(")");
        dans_boucle++; n->g = instruction(); dans_boucle--;
        sort();
        return n;
    }
    if (accepte("switch")) {
        n = noeud(I_SELON);
        exige("(");
        Noeud *s = valeur(expression());
        exige_entier(s);
        exige(")");
        n->c = converti(s, promu(s->type));
        Noeud *garde = selon_courant;
        selon_courant = n;
        n->g = instruction();
        selon_courant = garde;
        return n;
    }
    if (est(mot, "case") || est(mot, "default")) {
        if (!selon_courant) ERR_MOT(mot, "%s hors d'un switch", mot->t);
        n = noeud(I_CAS);
        n->lbl = etiquette_neuve();
        if (accepte("case")) {
            n->val = tronque(constante_entiere(), selon_courant->c->type);
            if (est(mot, "...")) ERR_MOT(mot, "les intervalles de case ne sont pas compiles par c17");
            for (Noeud *c = selon_courant->cas; c; c = c->cas_suivant) if (c->val == n->val) ERR_MOT(n->mot, "case en double");
            n->cas_suivant = selon_courant->cas; selon_courant->cas = n;
        } else { avance(); if (selon_courant->defaut) ERR_MOT(n->mot, "default en double"); selon_courant->defaut = n; }
        exige(":");
        n->g = est(mot, "}") ? noeud(I_RIEN) : instruction();
        return n;
    }
    if (accepte("break")) { if (!dans_boucle && !selon_courant) ERR_MOT(mot, "break hors d'une boucle"); exige(";"); return noeud(I_SORTIR); }
    if (accepte("continue")) { if (!dans_boucle) ERR_MOT(mot, "continue hors d'une boucle"); exige(";"); return noeud(I_CONTINUER); }
    if (accepte("return")) {
        n = noeud(I_RETOUR);
        Type *r = fonction_courante->type->base;
        if (!accepte(";")) {
            Noeud *e = valeur(expression());
            if (r->k == K_VOID) n->g = e;
            else if (r->k == K_STRUCT && !r->complexe) { if (e->type != nu(r)) ERR_MOT(n->mot, "structures de types differents"); n->g = e; }
            else { exige_scalaire(e); n->g = converti(e, r); }
            exige(";");
        }
        return n;
    }
    if (accepte("goto")) {
        n = noeud(I_ALLER);
        if (mot->genre != T_IDENT) ERR_MOT(mot, "etiquette attendue");
        n->nom = mot->t; n->lbl = marque(mot->t)->lbl;
        avance(); exige(";");
        return n;
    }
    if (mot->genre == T_IDENT && est(mot->s, ":")) {
        struct marque *m = marque(mot->t);
        if (m->posee) ERR_MOT(mot, "etiquette en double : %s", mot->t);
        m->posee = 1;
        avance(); avance();
        n = noeud(I_MARQUE);
        n->lbl = m->lbl;
        n->g = est(mot, "}") ? noeud(I_RIEN) : instruction();
        return n;
    }
    if ((est(mot, "__asm__") || est(mot, "asm")) && (est(mot->s, "(") || est(mot->s, "volatile") || est(mot->s, "__volatile__") || est(mot->s, "inline") || est(mot->s, "goto"))) return lit_assembleur();
    n = noeud(I_EXPR);
    n->g = expression();
    exige(";");
    return n;
}
