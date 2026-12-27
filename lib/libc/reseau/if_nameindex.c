struct if_nameindex *if_nameindex(void)
{
    static char lo[] = "lo";
    struct if_nameindex *t = calloc(2, sizeof *t);
    if (t) t[0].if_index = 1, t[0].if_name = lo;
    return t;
}
