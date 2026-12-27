int posix_memalign(void **res, size_t al, size_t n)
{
    if (al < sizeof(void *) || (al & (al - 1))) return EINVAL;
    if (al > 0x100000 || n > 0x4000000) return ENOMEM;
    int avant = errno;
    __verrou(&verrou_tas);
    char *p = alloue(n + al + sizeof(struct bloc) + 32);
    if (!p) { __deverrou(&verrou_tas); errno = avant; return ENOMEM; }
    char *a = (char *)(((uintptr_t)p + sizeof(struct bloc) + 16 + al - 1) & ~(uintptr_t)(al - 1));
    struct bloc *v = (struct bloc *)p - 1, *h = (struct bloc *)a - 1;      /* le debut redevient libre */
    h->taille = (char *)(v + 1) + v->taille - a; h->libre = 0; h->suiv = v->suiv;
    v->taille = (char *)h - (char *)(v + 1); v->suiv = h;
    if (queue == v) queue = h;
    rend(p);
    __deverrou(&verrou_tas);
    *res = a;
    return 0;
}
