/* arbre binaire simple, sans reequilibrage ; le premier champ d'un noeud est la cle */
struct noeud { const void *cle; struct noeud *g, *d; };
void *tsearch(const void *cle, void **racine, int (*f)(const void *, const void *))
{
    if (!racine) return NULL;
    struct noeud **p = (struct noeud **)racine;
    while (*p) {
        int c = f(cle, (*p)->cle);
        if (!c) return *p;
        p = c < 0 ? &(*p)->g : &(*p)->d;
    }
    struct noeud *n = malloc(sizeof *n);
    if (n) *n = (struct noeud){ cle, NULL, NULL }, *p = n;
    return n;
}
