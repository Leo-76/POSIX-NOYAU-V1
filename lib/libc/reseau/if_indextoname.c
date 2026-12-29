char *if_indextoname(unsigned i, char *n)
{
    if (i == 1) return strcpy(n, "lo");
    if (i == 2 && eth0_allumee()) return strcpy(n, "eth0");
    errno = ENXIO;
    return NULL;
}
