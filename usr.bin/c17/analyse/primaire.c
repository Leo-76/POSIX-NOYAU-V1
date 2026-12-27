static Noeud *primaire(void)
{
    Mot *m = mot;
    if (accepte("(")) {
        Noeud *n = expression();
        exige(")");
        return n;
    }
    if (m->genre == T_NOMBRE) return litteral_nombre();
    if (m->genre == T_CHAINE) return litteral_chaine();
    if (m->genre == T_CAR) {
        const char *p = strchr(m->t, '\'') + 1;
        Type *large = type_large(m->t);
        long c = large ? (long)caractere_large(&p) : (signed char)echappement(&p);
        avance();
        return constante(c, large ? large : &t_int);
    }
    if (accepte("sizeof") || accepte("_Alignof")) {
        int al = !strcmp(m->t, "_Alignof");
        Type *t;
        if (est(mot, "(") && est_type(mot->s)) { avance(); t = nom_de_type(); exige(")"); }
        else t = unaire()->type;
        if ((t->k == K_STRUCT && !t->complet) || (t->k == K_TABLEAU && t->n < 0)) ERR_MOT(m, "taille d'un type incomplet");
        return constante(al ? t->align : t->taille, &t_ulong);
    }
    if (accepte("__builtin_offsetof")) {
        exige("(");
        Type *t = nom_de_type();
        int decal = 0;
        exige(",");
        do {
            if (t->k != K_STRUCT || mot->genre != T_IDENT) ERR_MOT(mot, "membre attendu");
            Membre *x = cherche_membre(t, mot->t, &decal);
            if (!x) ERR_MOT(mot, "membre inconnu : %s", mot->t);
            t = x->type; avance();
            while (accepte("[")) { if (t->k != K_TABLEAU) ERR_MOT(mot, "indice hors d'un tableau"); t = t->base; decal += constante_entiere() * t->taille; exige("]"); }
        } while (accepte("."));
        exige(")");
        return constante(decal, &t_ulong);
    }
    if (accepte("__builtin_va_start")) {
        exige("(");
        Noeud *n = noeud(N_VA_DEBUT);
        n->g = valeur(affectation()); n->type = &t_void;
        while (!accepte(")")) avance();
        return n;
    }
    if (accepte("__builtin_va_end")) { exige("("); affectation(); exige(")"); return constante(0, &t_int); }
    if (accepte("__builtin_va_copy")) {
        exige("(");
        Noeud *n = noeud(N_VA_COPIE);
        n->g = valeur(affectation()); exige(",");
        n->d = valeur(affectation()); exige(")"); n->type = &t_void;
        return n;
    }
    if (accepte("__builtin_va_arg")) {
        exige("(");
        Noeud *n = noeud(N_VA_ARG);
        n->g = valeur(affectation()); exige(",");
        n->type = nom_de_type(); exige(")");
        if (!scalaire(n->type)) ERR_MOT(m, "va_arg : type non compile par c17");
        return n;
    }
    if (m->genre != T_IDENT) ERR_MOT(m, "expression attendue avant « %s »", m->t);
    if (est(m, "_Generic")) ERR_MOT(m, "_Generic n'est pas compile par c17");
    avance();
    if (!strcmp(m->t, "__func__")) {
        Var *v = chaine_anonyme(nom_fonction, (int)strlen(nom_fonction) + 1);
        Noeud *x = noeud(N_VAR);
        x->var = v; x->type = v->type;
        return x;
    }
    Var *v = cherche_var(m->t);
    if (!v) {
        if (!est(mot, "(")) ERR_MOT(m, "nom non declare : %s", m->t);
        ERR_MOT(m, "fonction non declaree : %s", m->t);
    }
    if (v->enum_) return constante(v->valeur, &t_int);
    if (v->typedef_) ERR_MOT(m, "type employe comme valeur : %s", m->t);
    Noeud *n = noeud(N_VAR);
    n->var = v; n->type = v->type; n->mot = m;
    return n;
}
