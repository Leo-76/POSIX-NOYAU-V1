static void libere(struct nd *n)
{
    while (n) { struct nd *s = n->suiv; libere(n->fils); libere(n->alt); free(n); n = s; }
}
int regcomp(regex_t *r, const char *motif, int drapeaux)
{
    struct analyse a = { motif, !!(drapeaux & REG_EXTENDED), !!(drapeaux & REG_ICASE), 0, 0 };
    struct nd *racine = nouveau(&a, N_GROUPE);
    if (!racine) return REG_ESPACE;
    racine->fils = alternative(&a, 0);
    if (!a.erreur && *a.p) a.erreur = REG_EPAREN;
    if (a.erreur) { libere(racine); return a.erreur; }
    r->__noeuds = racine; r->__drapeaux = drapeaux; r->re_nsub = a.ngroupes;
    return 0;
}
