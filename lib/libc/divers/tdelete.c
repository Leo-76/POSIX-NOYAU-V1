void *tdelete(const void *restrict cle, void **restrict racine, int (*f)(const void *, const void *))
{
    if (!racine || !*racine) return NULL;
    struct noeud **p = (struct noeud **)racine, *parent = (struct noeud *)racine;   /* valeur non nulle pour la racine */
    int c;
    while (*p && (c = f(cle, (*p)->cle))) parent = *p, p = c < 0 ? &(*p)->g : &(*p)->d;
    struct noeud *x = *p;
    if (!x) return NULL;
    if (!x->g) *p = x->d;
    else if (!x->d) *p = x->g;
    else {                              /* le plus petit du sous-arbre droit prend sa place */
        struct noeud **m = &x->d;
        while ((*m)->g) m = &(*m)->g;
        struct noeud *s = *m;
        *m = s->d; s->g = x->g; s->d = x->d; *p = s;
    }
    free(x);
    return parent;
}
