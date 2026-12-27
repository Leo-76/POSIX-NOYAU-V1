void *lsearch(const void *cle, void *base, size_t *n, size_t l, int (*f)(const void *, const void *))
{
    void *r = lfind(cle, base, n, l, f);
    if (!r) r = memcpy((char *)base + (*n)++ * l, cle, l);
    return r;
}
