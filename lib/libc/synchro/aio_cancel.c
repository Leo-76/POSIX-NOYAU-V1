int aio_cancel(int fd, struct aiocb *c)
{
    if (fcntl(fd, F_GETFL, 0) < 0) EN_ERREUR(EBADF);
    if (c && c->aio_fildes != fd) EN_ERREUR(EINVAL);
    int annulees = 0, en_cours = 0;
    __verrou(&verrou_aio);
    for (int i = 0; i < AIO_MAX; i++) {
        struct demande *d = &demandes[i];
        if (!d->etat || (c ? d->cb != c : d->cb->aio_fildes != fd)) continue;
        if (d->etat == 2) en_cours++;
        else annulees++, acheve(d, -1, ECANCELED);
    }
    __deverrou(&verrou_aio);
    return en_cours ? AIO_NOTCANCELED : annulees ? AIO_CANCELED : AIO_ALLDONE;
}
