FILE *fopen(const char *p, const char *m)
{
    int d, mode = lit_mode(m, &d);
    if (!mode) return NULL;
    int fd = open(p, d, 0666);
    if (fd < 0) return NULL;
    FILE *f = installe(fd, mode);
    if (!f) close(fd);
    return f;
}
