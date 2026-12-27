int pselect(int n, fd_set *l, fd_set *e, fd_set *x, const struct timespec *d, const sigset_t *m)
{
    struct sel s = { n, (unsigned long *)l, (unsigned long *)e, (unsigned long *)x, d, m };
    __entre_point(); int r = S1(select, &s); __sort_point();
    return r;
}
