int ttyname_r(int fd, char *d, size_t n)
{
    int avant = errno;
    char *t = ttyname(fd);
    if (!t) { int e = errno; errno = avant; return e ? e : ENOTTY; }
    if (strlen(t) >= n) return ERANGE;
    strcpy(d, t);
    return 0;
}
