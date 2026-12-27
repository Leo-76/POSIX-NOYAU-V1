char *dcngettext(const char *dom, const char *id, const char *id2, unsigned long n, int categorie)
{
    int e = errno;
    char *repli = (char *)(id2 && n != 1 ? id2 : id);
    if (!id) return NULL;
    struct catalogue *c = trouve(dom && *dom ? dom : domaine, categorie);
    size_t l = 0; const char *t = c && *id ? cherche(c, id, &l) : NULL;
    errno = e;
    if (!t) return repli;
    if (!id2) return (char *)t;
    const char *fin = t + l;
    for (unsigned long i = indice(c, n); i && t < fin; i--) t += strlen(t) + 1;
    return t < fin ? (char *)t : repli;
}
