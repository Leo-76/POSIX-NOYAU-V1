struct netent *getnetent(void)
{
    static struct netent e;
    if (!suivant(&reseaux)) return NULL;
    unsigned v = 0;
    for (const char *p = reseaux.mot[1]; *p; ) { char *f; v = v << 8 | strtoul(p, &f, 10); if (*f != '.') break; p = f + 1; }
    e.n_name = reseaux.mot[0]; e.n_aliases = reseaux.mot + 2; e.n_addrtype = AF_INET; e.n_net = v;
    return &e;
}
