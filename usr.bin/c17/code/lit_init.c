static long lit_init(Type *t, long decal, Liste *l)
{
    if (!attente && est(mot, "{")) {
        avance();
        if (!agregat(t)) { lit_init(t, decal, l); accepte(","); exige("}"); return 0; }
        return init_liste(t, decal, l, 1);
    }
    if (!attente && t->k == K_TABLEAU && t->base->k == K_CHAR && mot->genre == T_CHAINE) {
        Noeud *s = litteral_chaine();
        long n = s->type->n, garde = t->n >= 0 && t->n < n ? t->n : n;
        /* les octets sont relus dans les donnees en lecture seule */
        const unsigned char *o = sec[SEC_RO].p + syms[s->var->sym].valeur;
        for (long k = 0; k < garde; k++) element(l, decal + k, &t_char, constante((signed char)o[k], &t_char));
        return n;
    }
    if (!attente && t->k == K_TABLEAU && entier(t->base) && t->base->taille > 1 && mot->genre == T_CHAINE && type_large(mot->t)) {
        Noeud *s = litteral_chaine();
        long n = s->type->n, garde = t->n >= 0 && t->n < n ? t->n : n;
        const unsigned char *o = sec[SEC_RO].p + syms[s->var->sym].valeur;
        for (long k = 0; k < garde; k++) {
            unsigned c = 0;
            memcpy(&c, o + k * s->type->base->taille, s->type->base->taille);
            element(l, decal + k * t->base->taille, t->base, constante(c, t->base));
        }
        return n;
    }
    Noeud *e = attente;
    attente = NULL;
    if (t->k == K_TABLEAU) { attente = e; return init_liste(t, decal, l, 0); }
    if (!e) e = valeur(affectation());
    if (nu(t)->complexe) { exige_scalaire(e); element(l, decal, t, converti(e, t)); return 0; }
    if (t->k == K_STRUCT && !e->type->complexe) {
        if (e->type == nu(t)) { element(l, decal, t, e); return 0; }
        attente = e;
        return init_liste(t, decal, l, 0);
    }
    exige_scalaire(e);
    element(l, decal, t, converti(e, t));
    return 0;
}
