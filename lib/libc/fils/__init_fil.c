void __init_fil(void)
{
    struct __fil *f = &principal;
    if (__tls_modele.memoire) {          /* le premier fil doit avoir son bloc sous lui */
        char *m = mmap(NULL, place_tls() + sizeof *f, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (m == MAP_FAILED) _exit(127);
        f = (struct __fil *)(m + place_tls());
        *f = principal;
        f->soi = f;
        copie_tls(f);
    }
    __brut(SYS_fil_tls, (long)f, 0, 0);
    f->tid = (int)__brut(SYS_gettid, 0, 0, 0);
    vivants[0] = f;
}
int __plusieurs_fils(void) { return nb_fils > 1; }
