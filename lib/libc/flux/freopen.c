FILE *freopen(const char *p, const char *m, FILE *f)
{
    int d, mode = lit_mode(m, &d);
    fclose(f);
    if (!mode) return NULL;
    int fd = open(p, d, 0666);
    if (fd < 0) return NULL;
    memset(f, 0, sizeof *f);
    f->fd = fd; f->mode = mode; f->tampon = -1; f->retour = EOF; f->ouvert = 1;
    return f;
}
