struct servent *getservbyname(const char *n, const char *proto)
{
    struct servent *e;
    ouvre(&services, services.reste);
    while ((e = getservent()) && !(porte(&services, 2, n, 0) && (!proto || !strcmp(proto, e->s_proto)))) { }
    if (!e) fin_recherche(&services);
    return e;
}
