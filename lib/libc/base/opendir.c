DIR *opendir(const char *p)
{
    int f = open(p, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (f < 0) return NULL;
    DIR *d = malloc(sizeof *d);
    if (!d) { close(f); return NULL; }
    d->fd = f;
    return d;
}
