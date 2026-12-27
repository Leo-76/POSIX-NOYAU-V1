void *realloc(void *p, size_t n)
{
    if (!p) return malloc(n);
    size_t v = ((struct bloc *)p - 1)->taille;
    if (v >= n) return p;
    void *q = malloc(n);
    if (q) { memcpy(q, p, v); free(p); }
    return q;
}
