struct protoent *getprotobynumber(int n)
{
    struct protoent *e;
    ouvre(&protocoles, protocoles.reste);
    while ((e = getprotoent()) && e->p_proto != n) { }
    if (!e) fin_recherche(&protocoles);
    return e;
}
