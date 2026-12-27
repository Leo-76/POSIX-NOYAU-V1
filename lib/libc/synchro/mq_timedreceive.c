ssize_t mq_timedreceive(mqd_t q, char *m, size_t n, unsigned *prio, const struct timespec *t)
{
    __point_annulation();
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    if ((files[q].flags & O_ACCMODE) == O_WRONLY) EN_ERREUR(EBADF);
    if (n < (size_t)f->msgsize) EN_ERREUR(EMSGSIZE);
    __verrou(&f->verrou);
    while (!f->nb) {
        int e = EAGAIN;
        if (!(files[q].flags & O_NONBLOCK)) f->lecteurs_en_attente++, e = patiente(f, t), f->lecteurs_en_attente--;
        if (e) { __deverrou(&f->verrou); EN_ERREUR(e); }
    }
    struct message *x = NULL;
    for (long i = 0; i < f->maxmsg; i++) {
        struct message *y = case_msg(f, i);
        if (y->pris && (!x || y->prio > x->prio || (y->prio == x->prio && y->ordre < x->ordre))) x = y;
    }
    ssize_t l = x->longueur;
    memcpy(m, x->texte, l);
    if (prio) *prio = x->prio;
    x->pris = 0; f->nb--;
    change(f);
    __deverrou(&f->verrou);
    return l;
}
