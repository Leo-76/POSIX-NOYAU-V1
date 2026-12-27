char *initstate(unsigned g, char *tampon, size_t n)
{
    if (n < 16) { errno = EINVAL; return NULL; }
    char *avant = (char *)etat_r;
    etat_r = (unsigned long *)(((unsigned long)tampon + 7) & ~7UL);
    *etat_r = g;
    return avant;
}
