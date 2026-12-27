DIR *fdopendir(int f)
{
    struct stat s;
    if (fstat(f, &s)) return NULL;
    if (!S_ISDIR(s.st_mode)) { errno = ENOTDIR; return NULL; }
    DIR *d = malloc(sizeof *d);
    if (!d) return NULL;
    fcntl(f, F_SETFD, FD_CLOEXEC);
    d->fd = f;
    return d;
}
