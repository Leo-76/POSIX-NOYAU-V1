static void parcours(const struct noeud *n, void (*f)(const void *, VISIT, int), int niveau)
{
    if (!n->g && !n->d) { f(n, leaf, niveau); return; }
    f(n, preorder, niveau);
    if (n->g) parcours(n->g, f, niveau + 1);
    f(n, postorder, niveau);
    if (n->d) parcours(n->d, f, niveau + 1);
    f(n, endorder, niveau);
}
void twalk(const void *racine, void (*f)(const void *, VISIT, int)) { if (racine && f) parcours(racine, f, 0); }
