extern void (*__avant_close)(int);
static pid_t pid_travailleur;
static void finit_demandes(int fd)
{
    if (getpid() != pid_travailleur) return;      /* apres fork : pas de fil de travail ici */
    __verrou(&verrou_aio);
    for (int i = 0; i < AIO_MAX; i++) while (demandes[i].etat && demandes[i].cb->aio_fildes == fd) {
        u32 vu = achevees;
        __deverrou(&verrou_aio);
        __futex(&achevees, FUTEX_WAIT, vu, NULL);
        __verrou(&verrou_aio);
    }
    __deverrou(&verrou_aio);
}
static int demande(struct aiocb *cb, int op, struct liste *l)
{
    int fl = fcntl(cb->aio_fildes, F_GETFL, 0);
    if (fl < 0 || (op == OP_ECRIRE && (fl & O_ACCMODE) == O_RDONLY) || (op == OP_LIRE && (fl & O_ACCMODE) == O_WRONLY)) EN_ERREUR(EBADF);
    if (op != OP_SYNC && (cb->aio_reqprio || cb->aio_offset < 0 || (ssize_t)cb->aio_nbytes < 0)) EN_ERREUR(EINVAL);
    __verrou(&verrou_aio);
    int i = 0;
    while (i < AIO_MAX && demandes[i].etat) i++;
    if (i == AIO_MAX) { __deverrou(&verrou_aio); EN_ERREUR(EAGAIN); }
    if (!travailleur) {
        pthread_t t; sigset_t tout = ~0UL, avant;
        pthread_sigmask(SIG_SETMASK, &tout, &avant);
        int e = pthread_create(&t, NULL, travaille, NULL);
        pthread_sigmask(SIG_SETMASK, &avant, NULL);
        if (e) { __deverrou(&verrou_aio); EN_ERREUR(EAGAIN); }
        pthread_detach(t);
        travailleur = 1;
        pid_travailleur = getpid();
        __avant_close = finit_demandes;
    }
    cb->__erreur = EINPROGRESS; cb->__resultat = -1; cb->__magie = AIO_MAGIE;
    demandes[i] = (struct demande){ cb, op, 1, ordre_aio++, l };
    if (l) l->reste++;
    arrivees++;
    __futex(&arrivees, FUTEX_WAKE, 1, NULL);
    __deverrou(&verrou_aio);
    return 0;
}
