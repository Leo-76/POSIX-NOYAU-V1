void *tfind(const void *cle, void *const *racine, int (*f)(const void *, const void *))
{
    if (!racine) return NULL;
    struct noeud *p = *racine;
    while (p) {
        int c = f(cle, p->cle);
        if (!c) return p;
        p = c < 0 ? p->g : p->d;
    }
    return NULL;
}
