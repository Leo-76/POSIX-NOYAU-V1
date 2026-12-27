void *lfind(const void *cle, const void *base, size_t *n, size_t l, int (*f)(const void *, const void *))
{
    const char *p = base;
    for (size_t i = 0; i < *n; i++, p += l) if (!f(cle, p)) return (void *)p;
    return NULL;
}
