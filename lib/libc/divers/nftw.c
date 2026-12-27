int nftw(const char *depart, int (*f)(const char *, const struct stat *, int, struct FTW *), int fds, int drapeaux)
{
    struct marche m = { .f4 = f, .drapeaux = drapeaux };
    return marche(&m, depart);
}
