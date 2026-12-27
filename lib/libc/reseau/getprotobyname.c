struct protoent *getprotobyname(const char *n)
{
    struct protoent *e;
    ouvre(&protocoles, protocoles.reste);
    while ((e = getprotoent()) && !porte(&protocoles, 2, n, 0)) { }
    if (!e) fin_recherche(&protocoles);
    return e;
}
