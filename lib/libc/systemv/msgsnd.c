int msgsnd(int i, const void *m, size_t n, int f)
{
    __entre_point();
    int r = (int)cinq(SYS_msgsnd, i, (long)m, (long)n, f, 0);
    __sort_point();
    return r;
}
