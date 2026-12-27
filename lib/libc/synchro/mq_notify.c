struct avis { struct file_msg *f; u32 vu; void (*fn)(union sigval); union sigval v; };
static void *attend_avis(void *arg)
{
    struct avis a = *(struct avis *)arg;
    free(arg);
    while (__atomic_load_n(&a.f->notif_seq, __ATOMIC_SEQ_CST) == a.vu) __futex(&a.f->notif_seq, FUTEX_WAIT, a.vu, NULL);
    a.fn(a.v);
    return NULL;
}
int mq_notify(mqd_t q, const struct sigevent *s)
{
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    if (!s) { if (f->notif_pid == getpid()) f->notif_pid = 0; return 0; }
    if (s->sigev_notify == SIGEV_SIGNAL && (s->sigev_signo < 0 || s->sigev_signo >= NSIG)) EN_ERREUR(EINVAL);
    __verrou(&f->verrou);
    if (f->notif_pid && !kill(f->notif_pid, 0)) { __deverrou(&f->verrou); EN_ERREUR(EBUSY); }
    f->notif_pid = getpid(); f->notif_genre = s->sigev_notify; f->notif_signo = s->sigev_signo; f->notif_valeur = s->sigev_value;
    u32 vu = f->notif_seq;
    __deverrou(&f->verrou);
    if (s->sigev_notify == SIGEV_THREAD) {
        struct avis *a = malloc(sizeof *a); pthread_t t;
        *a = (struct avis){ f, vu, s->sigev_notify_function, s->sigev_value };
        if (!pthread_create(&t, s->sigev_notify_attributes, attend_avis, a)) pthread_detach(t);
    }
    return 0;
}
