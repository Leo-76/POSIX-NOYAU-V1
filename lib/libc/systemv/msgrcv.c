ssize_t msgrcv(int i, void *m, size_t n, long type, int f)
{
    __entre_point();
    ssize_t r = cinq(SYS_msgrcv, i, (long)m, (long)n, type, f);
    __sort_point();
    return r;
}
