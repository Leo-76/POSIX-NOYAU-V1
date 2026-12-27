int ptsname_r(int fd, char *d, size_t taille)
{
    int n, avant = errno;
    if (S3(ioctl, fd, TIOCGPTN, &n)) { int e = errno; errno = avant; return e; }
    if (taille < sizeof "/dev/pts/0") return ERANGE;
    strcpy(d, "/dev/pts/0"); d[9] = (char)('0' + n);
    return 0;
}
