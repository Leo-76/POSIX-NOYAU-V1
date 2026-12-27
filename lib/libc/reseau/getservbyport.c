struct servent *getservbyport(int port, const char *proto)
{
    struct servent *e;
    ouvre(&services, services.reste);
    while ((e = getservent()) && !(e->s_port == port && (!proto || !strcmp(proto, e->s_proto)))) { }
    if (!e) fin_recherche(&services);
    return e;
}
