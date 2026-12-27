int readdir_r(DIR *d, struct dirent *e, struct dirent **r)
{
    int avant = errno;
    errno = 0;
    struct dirent *x = readdir(d);
    int err = errno;
    errno = avant;
    if (x) *e = *x;
    *r = x ? e : NULL;
    return x ? 0 : err;
}
