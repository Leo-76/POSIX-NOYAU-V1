struct servent *getservent(void)
{
    static struct servent e;
    while (suivant(&services)) {
        char *p = strchr(services.mot[1], '/');
        if (!p) continue;
        *p = 0;
        e.s_name = services.mot[0]; e.s_port = htons(atoi(services.mot[1])); e.s_proto = p + 1; e.s_aliases = services.mot + 2;
        return &e;
    }
    return NULL;
}
