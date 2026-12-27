FILE *open_memstream(char **rend, size_t *taille)
{
    if (!rend || !taille) { errno = EINVAL; return NULL; }
    struct memoire *m = calloc(1, sizeof *m);
    if (!m || !(m->d = calloc(1, 64))) { free(m); errno = ENOMEM; return NULL; }
    m->cap = 64; m->grandit = 1; m->rend = rend; m->rend_taille = taille;
    FILE *f = flux_memoire(m, ECRIT);
    if (f) mem_rend(m); else free(m->d);
    return f;
}
