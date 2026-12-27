static FILE *flux_memoire(struct memoire *m, int mode)
{
    FILE *f = installe(-1, mode);
    if (!f) { if (m->a_liberer) free(m->d); free(m); return NULL; }
    f->m = m; f->tampon = _IOFBF;
    return f;
}
FILE *fmemopen(void *restrict tampon, size_t n, const char *restrict mode)
{
    int d, md = lit_mode(mode, &d);
    if (!md) return NULL;
    struct memoire *m = calloc(1, sizeof *m);
    if (!m) return NULL;
    m->cap = n; m->d = tampon;
    if (!tampon) { if (!(m->d = calloc(1, n + 1))) { free(m); errno = ENOMEM; return NULL; } m->a_liberer = 1; }
    if (*mode == 'r') m->len = n;
    else if (*mode == 'w') { if (n) m->d[0] = 0; }
    else { m->ajout = 1; m->len = m->pos = strnlen(m->d, n); }
    return flux_memoire(m, md);
}
