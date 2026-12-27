ssize_t aio_return(struct aiocb *c)
{
    if (c->__magie != AIO_MAGIE) EN_ERREUR(EINVAL);
    if (c->__erreur == EINPROGRESS) return -1;       /* resultat indefini : errno intact */
    c->__magie = 0;                                  /* le resultat ne se reprend qu'une fois */
    if (c->__erreur) errno = c->__erreur;
    return c->__resultat;
}
