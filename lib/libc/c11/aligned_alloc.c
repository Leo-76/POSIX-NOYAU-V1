void *aligned_alloc(size_t al, size_t n)
{
    void *p = NULL;
    if (!al || (al & (al - 1))) { errno = EINVAL; return NULL; }
    int e = posix_memalign(&p, al < sizeof(void *) ? sizeof(void *) : al, n);
    if (e) errno = e;
    return p;
}
