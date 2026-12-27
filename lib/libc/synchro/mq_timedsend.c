/* attend que la file change ; 0, ou un numero d'erreur */
static int patiente(struct file_msg *f, const struct timespec *echeance)
{
    struct timespec r, *d = NULL;
    if (echeance) {
        if (!delai_bon(echeance)) return EINVAL;
        if (!__reste(CLOCK_REALTIME, echeance, &r)) return ETIMEDOUT;
        d = &r;
    }
    u32 vu = f->evolution;
    __deverrou(&f->verrou);
    __entre_point();
    int e = __futex(&f->evolution, FUTEX_WAIT | (d ? 0 : FUTEX_RELANCE), vu, d);
    __sort_point();
    __verrou(&f->verrou);
    return e == -EINTR ? EINTR : 0;
}
static void change(struct file_msg *f) { f->evolution++; __futex(&f->evolution, FUTEX_WAKE, 128, NULL); }
int mq_timedsend(mqd_t q, const char *m, size_t n, unsigned prio, const struct timespec *t)
{
    __point_annulation();
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    if ((files[q].flags & O_ACCMODE) == O_RDONLY) EN_ERREUR(EBADF);
    if (prio >= MQ_PRIO_MAX) EN_ERREUR(EINVAL);
    if (n > (size_t)f->msgsize) EN_ERREUR(EMSGSIZE);
    __verrou(&f->verrou);
    while (f->nb == f->maxmsg) {
        int e = files[q].flags & O_NONBLOCK ? EAGAIN : patiente(f, t);
        if (e) { __deverrou(&f->verrou); EN_ERREUR(e); }
    }
    long i = 0;
    while (case_msg(f, i)->pris) i++;
    struct message *x = case_msg(f, i);
    x->pris = 1; x->prio = prio; x->longueur = n; x->ordre = f->ordre++;
    memcpy(x->texte, m, n);
    int pid = 0, genre = 0, signo = 0; union sigval v = { 0 };
    if (!f->nb++ && !f->lecteurs_en_attente && f->notif_pid) {
        pid = f->notif_pid; genre = f->notif_genre; signo = f->notif_signo; v = f->notif_valeur;
        f->notif_pid = 0; f->notif_seq++;
    }
    change(f);
    __deverrou(&f->verrou);
    if (pid && genre == SIGEV_SIGNAL && signo) {
        siginfo_t s; memset(&s, 0, sizeof s); s.si_code = SI_MESGQ; s.si_value = v;
        int avant = errno;
        syscall(SYS_sigqueue, pid, signo, (long)&s);
        errno = avant;
    }
    if (pid && genre == SIGEV_THREAD) __futex(&f->notif_seq, FUTEX_WAKE, 128, NULL);
    return 0;
}
