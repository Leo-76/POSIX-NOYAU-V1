int copyinstr(char *d, u64 s, u64 max)
{
    for (u64 i = 0; i < max; i++) {
        if ((i == 0 || !((s + i) & (PAGE - 1))) && !user_ok(s + i, 1, 0)) return -EFAULT;
        if (!(d[i] = *(char *)(s + i))) return (int)i;
    }
    return -ENAMETOOLONG;
}
