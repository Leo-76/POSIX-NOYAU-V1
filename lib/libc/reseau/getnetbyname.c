struct netent *getnetbyname(const char *n)
{
    struct netent *e;
    ouvre(&reseaux, reseaux.reste);
    while ((e = getnetent()) && !porte(&reseaux, 2, n, 0)) { }
    if (!e) fin_recherche(&reseaux);
    return e;
}
