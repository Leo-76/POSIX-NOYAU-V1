static size_t ecrit_flux(const void *s, size_t t, size_t nb, FILE *f)
{
    size_t total = t * nb, i = 0;
    if (!total || !(f->mode & ECRIT)) { if (total) f->erreur = 1, errno = EBADF; return 0; }
    prepare(f); inscrit();
    if (!f->ecriture) abandonne_lecture(f), f->ecriture = 1;
    int saut = 0;
    for (; i < total; i++) {
        if (f->n == f->taille && vide(f)) return i / t;
        saut |= (f->b[f->n++] = ((const char *)s)[i]) == '\n';
    }
    if ((f->tampon == _IONBF || (f->tampon == _IOLBF && saut)) && vide(f)) return 0;
    return nb;
}
static int octet(FILE *f)
{
    if (f->retour != EOF) { int c = f->retour; f->retour = EOF; return c; }
    if (!(f->mode & LIT)) { f->erreur = 1; return EOF; }
    prepare(f);
    if (f->ecriture) { vide(f); f->ecriture = 0; f->n = f->pos = 0; }
    if (f->pos == f->n) {
        if (f == stdin && stdout->tampon == _IOLBF) vide(stdout);
        ssize_t r = es_lit(f, f->b, f->tampon == _IONBF ? 1 : f->taille);
        if (r <= 0) { if (r) f->erreur = 1; else f->fin = 1; return EOF; }
        f->n = r; f->pos = 0;
    }
    return (u8)f->b[f->pos++];
}
size_t fread(void *d, size_t t, size_t nb, FILE *f)
{
    size_t i = 0;
    for (int c; i < t * nb && (c = octet(f)) != EOF; i++) ((char *)d)[i] = (char)c;
    return t ? i / t : 0;
}
