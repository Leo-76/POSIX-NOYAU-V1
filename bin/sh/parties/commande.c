/* le premier mot d'une commande est-il un alias ? son texte prend sa place dans la ligne */
static void developpe_alias(struct entree *e)
{
    while (voir(e) == T_MOT) {
        struct alias *a = cherche_alias(e->mot);
        if (!a || e->nactifs == 16) return;
        for (int i = 0; i < e->nactifs; i++) if (!strcmp(e->actifs[i].nom, a->nom) && e->pos <= e->actifs[i].fin) return;
        struct tampon t = { 0 };
        ajoute_s(&t, "");
        for (size_t i = 0; i < e->pos; i++) ajoute(&t, e->l.s[i]);
        ajoute_s(&t, a->val);
        for (size_t i = e->pos; i < e->l.n; i++) ajoute(&t, e->l.s[i]);
        size_t l = strlen(a->val);
        for (int i = 0; i < e->nactifs; i++) if (e->actifs[i].fin >= e->pos) e->actifs[i].fin += l;
        e->actifs[e->nactifs].nom = a->nom; e->actifs[e->nactifs++].fin = e->pos + l;
        free(e->l.s); e->l = t;
        free(e->mot); e->avance = 0;
    }
}
static struct noeud *commande(struct entree *e)
{
    developpe_alias(e);
    struct noeud *n = composee(e);
    if (n) { while (!e->erreur && redirection(e, n)) { } return n; }
    n = noeud(N_CMD, NULL, NULL);
    for (;;) {
        if (redirection(e, n)) continue;
        if (voir(e) == T_MOT) {
            pousse(&n->mots, e->mot); prend(e);
            if (n->mots.n == 1 && voir(e) == T_PO) {             /* nom() corps */
                prend(e);
                if (voir(e) != T_PF) { erreur(e, "\")\" attendu"); return n; }
                prend(e); sauts(e);
                struct noeud *f = noeud(N_FONCTION, composee(e), NULL);
                if (!f->a) erreur(e, "corps de fonction attendu");
                else while (redirection(e, f->a)) { }
                f->nom = n->mots.v[0];
                return f;
            }
            continue;
        }
        break;
    }
    if (!n->mots.n && !n->redirs) erreur(e, "commande attendue");
    return n;
}
