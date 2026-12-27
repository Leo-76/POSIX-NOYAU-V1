int setvbuf(FILE *f, char *b, int mode, size_t n)
{
    if (mode < _IOFBF || mode > _IONBF) return -1;
    vide(f); f->tampon = mode;
    if (b && n) f->b = b, f->taille = n;
    return 0;
}
