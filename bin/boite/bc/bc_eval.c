static nb *bc_eval(struct bn *n)
{
    if (bc_faute) return bc_petit(0);
    switch (n->genre) {
    case BN_NOMBRE: return bc_lit_nombre(n->texte);
    case BN_VAR: case BN_SPECIAL: return bc_lis_var(n, NULL);
    case BN_CASE: return bc_copie(*bc_case(n));
    case BN_APPEL: return bc_appel(n);
    case BN_FONCTION: {
        nb *a = bc_eval(n->a), *r;
        if (n->op == 'r') r = bc_racine(a);
        else if (n->op == 's') r = bc_petit(a->ech);
        else {
            int k = a->len; while (k > 0 && !a->d[k - 1]) k--;
            r = bc_petit(k > a->ech ? k : a->ech ? a->ech : 1);
        }
        free(a);
        return r;
    }
    case BN_MOINS: { nb *a = bc_eval(n->a); a->neg = !a->neg && !bc_nul(a); return a; }
    case BN_NON: { nb *a = bc_eval(n->a), *r = bc_petit(bc_nul(a)); free(a); return r; }
    case BN_ET: case BN_OU: {
        nb *a = bc_eval(n->a); int v = !bc_nul(a); free(a);
        if (v == (n->genre == BN_ET)) { a = bc_eval(n->b); v = !bc_nul(a); free(a); }
        return bc_petit(v);
    }
    case BN_BINAIRE: {
        nb *a = bc_eval(n->a), *b = bc_eval(n->b), *r = bc_calcule(n->op, a, b);
        free(a); free(b);
        return r;
    }
    case BN_AFFECTE: {
        nb *v = bc_eval(n->b), **e = n->a->genre == BN_CASE ? bc_case(n->a) : NULL;
        if (n->op) { nb *a = bc_lis_var(n->a, e), *r = bc_calcule(n->op, a, v); free(a); free(v); v = r; }
        if (!bc_faute) bc_pose(n->a, e, v);
        return v;
    }
    case BN_AVANT: case BN_APRES: {
        nb **e = n->a->genre == BN_CASE ? bc_case(n->a) : NULL, *a = bc_lis_var(n->a, e), *un = bc_petit(1), *r = bc_somme(a, un, n->op == '-');
        bc_pose(n->a, e, r);
        free(un);
        if (n->genre == BN_AVANT) { free(a); return r; }
        free(r);
        return a;
    }
    }
    bc_erreur("expression attendue");
    return bc_petit(0);
}
