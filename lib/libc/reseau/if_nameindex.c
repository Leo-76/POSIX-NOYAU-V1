struct if_nameindex *if_nameindex(void)
{
    static char lo[] = "lo", eth[] = "eth0";
    struct if_nameindex *t = calloc(3, sizeof *t);
    if (!t) return NULL;
    t[0].if_index = 1, t[0].if_name = lo;
    if (eth0_allumee()) t[1].if_index = 2, t[1].if_name = eth;
    return t;
}
