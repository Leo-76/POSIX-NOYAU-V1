void *page_alloc(void)
{
    struct libre *p = libres;
    if (!p) return NULL;
    libres = p->suiv; n_libres--;
    memset(p, 0, PAGE);
    refs[(u64)p / PAGE] = 1;
    vm_compteurs.donnees++;
    return p;
}
