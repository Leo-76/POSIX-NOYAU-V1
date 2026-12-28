FILE *open_wmemstream(wchar_t **rend, size_t *taille)
{
    if (!rend || !taille) { errno = EINVAL; return NULL; }
    struct memoire *m = calloc(1, sizeof *m);
    if (!m || !(m->d = calloc(16, sizeof(wchar_t)))) { free(m); errno = ENOMEM; return NULL; }
    m->cap = 16; m->grandit = 1; m->large = 1; m->rend = (char **)rend; m->rend_taille = taille;
    FILE *f = flux_memoire(m, ECRIT);
    if (f) mem_rend(m); else free(m->d);
    return f;
}
