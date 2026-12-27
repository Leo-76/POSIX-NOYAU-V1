struct netent *getnetbyaddr(unsigned a, int f)
{
    struct netent *e;
    ouvre(&reseaux, reseaux.reste);
    while ((e = getnetent()) && !(e->n_net == a && e->n_addrtype == f)) { }
    if (!e) fin_recherche(&reseaux);
    return e;
}
