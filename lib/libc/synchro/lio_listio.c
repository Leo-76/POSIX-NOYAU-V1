int lio_listio(int mode, struct aiocb *const cbs[], int n, struct sigevent *s)
{
    if ((mode != LIO_WAIT && mode != LIO_NOWAIT) || n < 0 || n > AIO_LISTIO_MAX) EN_ERREUR(EINVAL);
    struct liste *l = NULL;
    if (mode == LIO_NOWAIT && s) {
        if (!(l = malloc(sizeof *l))) EN_ERREUR(EAGAIN);
        l->reste = 1; l->sig = *s;         /* 1 : la mise en file elle-meme */
    }
    int echec = 0;
    for (int i = 0; i < n; i++) {
        struct aiocb *c = cbs[i];
        if (!c || c->aio_lio_opcode == LIO_NOP) continue;
        int op = c->aio_lio_opcode == LIO_READ ? OP_LIRE : c->aio_lio_opcode == LIO_WRITE ? OP_ECRIRE : -1;
        if (op < 0 || demande(c, op, l)) { c->__erreur = op < 0 ? EINVAL : errno; c->__resultat = -1; echec = 1; }
    }
    if (l) {
        __verrou(&verrou_aio);
        int fini = !--l->reste;
        __deverrou(&verrou_aio);
        if (fini) previent(&l->sig), free(l);
    }
    if (mode == LIO_WAIT) for (int i = 0; i < n; i++) {
        struct aiocb *c = cbs[i];
        if (!c || c->aio_lio_opcode == LIO_NOP) continue;
        while (c->__erreur == EINPROGRESS) {
            u32 vu = __atomic_load_n(&achevees, __ATOMIC_SEQ_CST);
            if (c->__erreur != EINPROGRESS) break;
            if (__futex(&achevees, FUTEX_WAIT, vu, NULL) == -EINTR) EN_ERREUR(EINTR);
        }
        if (c->__erreur) echec = 1;
    }
    if (echec) EN_ERREUR(EIO);
    return 0;
}
