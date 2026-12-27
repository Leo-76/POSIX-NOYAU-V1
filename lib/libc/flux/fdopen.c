static int lit_mode(const char *m, int *drapeaux)
{
    int plus = !!strchr(m, '+');
    if (*m == 'r') *drapeaux = plus ? O_RDWR : O_RDONLY;
    else if (*m == 'w') *drapeaux = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_TRUNC;
    else if (*m == 'a') *drapeaux = (plus ? O_RDWR : O_WRONLY) | O_CREAT | O_APPEND;
    else { errno = EINVAL; return 0; }
    return plus ? LIT | ECRIT : *m == 'r' ? LIT : ECRIT;
}
static FILE *installe(int fd, int mode)
{
    for (int i = 0; i < FOPEN_MAX; i++) if (!flux[i].ouvert) {
        FILE *f = &flux[i];
        memset(f, 0, sizeof *f);
        f->fd = fd; f->mode = mode; f->tampon = -1; f->retour = EOF; f->ouvert = 1;
        inscrit();
        return f;
    }
    errno = EMFILE;
    return NULL;
}
FILE *fdopen(int fd, const char *m) { int d, mode = lit_mode(m, &d); return mode ? installe(fd, mode) : NULL; }
