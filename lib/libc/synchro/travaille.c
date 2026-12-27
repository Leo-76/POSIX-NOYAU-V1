/* ---------- entrees-sorties asynchrones ---------- */
enum { OP_LIRE, OP_ECRIRE, OP_SYNC };
struct liste { int reste; struct sigevent sig; };
static struct demande { struct aiocb *cb; int op, etat; u64 ordre; struct liste *liste; } demandes[AIO_MAX];    /* etat : 0 libre, 1 en file, 2 en cours */
static u32 verrou_aio, arrivees, achevees;
static u64 ordre_aio;
static int travailleur;

#define AIO_MAGIE 0x41494f21u
static void previent(const struct sigevent *s)
{
    if (s->sigev_notify == SIGEV_SIGNAL && s->sigev_signo > 0) {
        siginfo_t i; memset(&i, 0, sizeof i); i.si_code = SI_ASYNCIO; i.si_value = s->sigev_value;
        syscall(SYS_sigqueue, getpid(), s->sigev_signo, (long)&i);
    } else if (s->sigev_notify == SIGEV_THREAD && s->sigev_notify_function) s->sigev_notify_function(s->sigev_value);
}
/* range le resultat d'une demande (verrou pris) puis previent */
static void acheve(struct demande *d, ssize_t r, int erreur)
{
    struct aiocb *cb = d->cb; struct liste *l = d->liste;
    struct sigevent s = cb->aio_sigevent;
    cb->__resultat = r;
    __atomic_store_n(&cb->__erreur, erreur, __ATOMIC_SEQ_CST);
    d->etat = 0;
    achevees++;
    __futex(&achevees, FUTEX_WAKE, 128, NULL);
    __deverrou(&verrou_aio);
    previent(&s);
    if (l && !--l->reste) { previent(&l->sig); free(l); }
    __verrou(&verrou_aio);
}
static void *travaille(void *x)
{
    __verrou(&verrou_aio);
    for (;;) {
        struct demande *d = NULL;
        for (int i = 0; i < AIO_MAX; i++) if (demandes[i].etat == 1 && (!d || demandes[i].ordre < d->ordre)) d = &demandes[i];
        if (!d) {
            u32 vu = arrivees;
            __deverrou(&verrou_aio);
            __futex(&arrivees, FUTEX_WAIT, vu, NULL);
            __verrou(&verrou_aio);
            continue;
        }
        d->etat = 2;
        struct aiocb *cb = d->cb; int op = d->op;
        __deverrou(&verrou_aio);
        ssize_t r; void *b = (void *)cb->aio_buf; int fl = fcntl(cb->aio_fildes, F_GETFL, 0);
        if (op == OP_SYNC) r = fsync(cb->aio_fildes);
        else {
            if (op == OP_LIRE) r = pread(cb->aio_fildes, b, cb->aio_nbytes, cb->aio_offset);
            else if (fl >= 0 && (fl & O_APPEND)) r = write(cb->aio_fildes, b, cb->aio_nbytes);
            else r = pwrite(cb->aio_fildes, b, cb->aio_nbytes, cb->aio_offset);
            if (r < 0 && errno == ESPIPE) r = op == OP_LIRE ? read(cb->aio_fildes, b, cb->aio_nbytes) : write(cb->aio_fildes, b, cb->aio_nbytes);
        }
        int e = r < 0 ? errno : 0;
        __verrou(&verrou_aio);
        acheve(d, r, e);
    }
    return x;
}
