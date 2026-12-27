int ppoll(struct pollfd *f, nfds_t n, const struct timespec *delai, const sigset_t *masque)
{
    __entre_point();
    int r = (int)cinq(SYS_ppoll, (long)f, (long)n, (long)delai, (long)masque, 0);
    __sort_point();
    return r;
}
