/* pas de donnees hors bande : on n'est jamais a la marque */
int sockatmark(int s)
{
    int t; socklen_t n = sizeof t;
    return getsockopt(s, SOL_SOCKET, SO_TYPE, &t, &n) ? -1 : 0;
}
