static void unite(Mot *m)
{
    mot = m;
    portee = NULL; entre();
    Var *va = declare("__builtin_va_list_inutile", &t_int);
    va->typedef_ = 1;
    while (mot->genre != T_FIN) {
        if (accepte(";")) continue;
        if (accepte("_Static_assert")) {
            exige("(");
            if (!constante_entiere()) ERR_MOT(mot, "assertion fausse");
            if (accepte(",")) avance();
            exige(")"); exige(";");
            continue;
        }
        if (!est_type(mot)) ERR_MOT(mot, "declaration attendue avant « %s »", mot->t);
        int stockage = 0;
        Type *base = specificateurs(&stockage);
        int premier = 1;
        while (!accepte(";")) {
            if (!premier) exige(",");
            char *nom = NULL;
            Type *t = declarateur(base, &nom);
            accepte_attributs(NULL);
            if (!nom) ERR_MOT(mot, "nom attendu");
            if (stockage & S_TYPEDEF) { Var *v = declare(nom, t); v->typedef_ = 1; premier = 0; continue; }
            Var *v = cherche_var(nom);
            if (!v || v->typedef_ || v->enum_) { v = declare(nom, t); v->valeur = !!(stockage & S_STATIC); }
            else if (t->k == K_FONCTION && t->ancien && v->type->k == K_FONCTION && !v->type->ancien) { }          /* le prototype reste */
            else if (t->k != K_TABLEAU || t->n >= 0) v->type = t;
            int statique = (stockage & S_STATIC) || v->valeur;          /* le premier "static" reste */
            if (t->k == K_FONCTION) {
                if (premier && (est(mot, "{") || (t->nanciens && est_type(mot)))) { if (v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, !statique); fonction(v, nom, t, statique); break; }
                if (statique && v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, 0);
                premier = 0;
                continue;
            }
            premier = 0;
            if (stockage & S_FIL) v->tls = 1;
            int init = accepte("=");
            if (init) emet_objet(v, nom, !statique, 1);
            else if (!(stockage & S_EXTERN) && (v->sym < 0 || syms[v->sym].sec == SEC_AUCUNE)) emet_objet(v, nom, !statique, 0);
        }
    }
}
