/* Semaphores, files de messages et entrees-sorties asynchrones */
#include <libc.h>
#include <pthread.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <mqueue.h>
#include <aio.h>

#define MAGIE 0x53454d41u
#define EN_ERREUR(e) do { errno = (e); return -1; } while (0)
int __retire_objet(const char *);
static int delai_bon(const struct timespec *t) { return t->tv_nsec >= 0 && t->tv_nsec < 1000000000; }

/* ---------- semaphores ---------- */
int sem_init(sem_t *s, int partage, unsigned v)
{
    if (v > SEM_VALUE_MAX) EN_ERREUR(EINVAL);
    *s = (sem_t){ v, 0, partage, MAGIE };
    return 0;
}
int sem_destroy(sem_t *s) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); if (s->attentes) EN_ERREUR(EBUSY); s->magie = 0; return 0; }
static int essaie(sem_t *s)
{
    u32 v = __atomic_load_n(&s->valeur, __ATOMIC_SEQ_CST);
    while (v) if (__atomic_compare_exchange_n(&s->valeur, &v, v - 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) return 1;
    return 0;
}
static int attend(sem_t *s, const struct timespec *echeance)
{
    if (s->magie != MAGIE) EN_ERREUR(EINVAL);
    __point_annulation();
    for (;;) {
        if (essaie(s)) return 0;
        struct timespec r, *d = NULL;
        if (echeance) {
            if (!delai_bon(echeance)) EN_ERREUR(EINVAL);
            if (!__reste(CLOCK_REALTIME, echeance, &r)) EN_ERREUR(ETIMEDOUT);
            d = &r;
        }
        __atomic_add_fetch(&s->attentes, 1, __ATOMIC_SEQ_CST);
        __entre_point();
        int e = __futex(&s->valeur, FUTEX_WAIT | (d ? 0 : FUTEX_RELANCE), 0, d);
        __sort_point();
        __atomic_sub_fetch(&s->attentes, 1, __ATOMIC_SEQ_CST);
        if (e == -EINTR) EN_ERREUR(EINTR);
    }
}
int sem_wait(sem_t *s) { return attend(s, NULL); }
int sem_timedwait(sem_t *s, const struct timespec *t) { return attend(s, t); }
int sem_trywait(sem_t *s) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); if (!essaie(s)) EN_ERREUR(EAGAIN); return 0; }
int sem_post(sem_t *s)
{
    if (s->magie != MAGIE) EN_ERREUR(EINVAL);
    if (s->valeur >= SEM_VALUE_MAX) EN_ERREUR(EOVERFLOW);
    __atomic_add_fetch(&s->valeur, 1, __ATOMIC_SEQ_CST);
    if (s->attentes) __futex(&s->valeur, FUTEX_WAKE, 1, NULL);
    return 0;
}
int sem_getvalue(sem_t *s, int *v) { if (s->magie != MAGIE) EN_ERREUR(EINVAL); *v = s->valeur; return 0; }
static struct { sem_t *s; ino_t ino; int refs; } ouverts[64];
static u32 verrou_sem;
sem_t *sem_open(const char *nom, int drapeaux, ...)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/sem", nom, c);
    if (e) { errno = e; return SEM_FAILED; }
    mode_t mode = 0; unsigned v = 0;
    if (drapeaux & O_CREAT) {
        va_list a; va_start(a, drapeaux); mode = va_arg(a, int); v = va_arg(a, unsigned); va_end(a);
        if (v > SEM_VALUE_MAX) { errno = EINVAL; return SEM_FAILED; }
        /* l'objet est prepare a part puis nomme d'un coup */
        char t[PATH_MAX]; snprintf(t, sizeof t, "/dev/sem/.%d.%d", (int)getpid(), (int)pthread_self() & 0xffffff);
        sem_t s; sem_init(&s, 1, v);
        int f = open(t, O_WRONLY | O_CREAT | O_TRUNC, mode);
        if (f < 0) return SEM_FAILED;
        write(f, &s, sizeof s); close(f);
        int lie = link(t, c), err = errno;
        unlink(t);
        if (lie && (err != EEXIST || (drapeaux & O_EXCL))) { errno = err; return SEM_FAILED; }
    }
    int f = open(c, O_RDWR);
    if (f < 0) return SEM_FAILED;
    struct stat st; fstat(f, &st);
    __verrou(&verrou_sem);
    int libre = -1;
    sem_t *r = SEM_FAILED;
    for (int i = 0; i < 64; i++) {
        if (ouverts[i].refs && ouverts[i].ino == st.st_ino) { ouverts[i].refs++; r = ouverts[i].s; break; }
        if (!ouverts[i].refs && libre < 0) libre = i;
    }
    if (!r && libre >= 0) {
        void *m = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
        if (m != MAP_FAILED) ouverts[libre].s = r = m, ouverts[libre].ino = st.st_ino, ouverts[libre].refs = 1;
    } else if (!r) errno = EMFILE;
    __deverrou(&verrou_sem);
    close(f);
    return r;
}
int sem_close(sem_t *s)
{
    for (int i = 0; i < 64; i++) if (ouverts[i].refs && ouverts[i].s == s) {
        if (!--ouverts[i].refs) munmap(s, sizeof *s);
        return 0;
    }
    EN_ERREUR(EINVAL);
}
int sem_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/sem", nom, c);
    if (e) EN_ERREUR(e == EINVAL ? ENOENT : e);
    return __retire_objet(c);
}

/* ---------- files de messages ---------- */
struct file_msg {
    u32 verrou, evolution;              /* evolution change a chaque envoi et reception */
    long maxmsg, msgsize, nb, lecteurs_en_attente;
    u64 ordre;
    int notif_pid, notif_genre, notif_signo; union sigval notif_valeur; u32 notif_seq;
    mode_t mode;
};
struct message { u64 ordre; u32 prio, longueur; int pris; int rembourrage; char texte[]; };
static struct { struct file_msg *f; size_t taille; int flags; } files[MQ_OPEN_MAX];
static size_t pas(long msgsize) { return (sizeof(struct message) + msgsize + 7) & ~7UL; }
static struct message *case_msg(struct file_msg *f, long i) { return (struct message *)((char *)(f + 1) + i * pas(f->msgsize)); }

mqd_t mq_open(const char *nom, int drapeaux, ...)
{
    char c[PATH_MAX];
    int e = nom[0] != '/' ? EINVAL : __nom_objet("/dev/mqueue", nom, c);
    if (e) EN_ERREUR(e);
    if ((drapeaux & O_ACCMODE) == 3) EN_ERREUR(EINVAL);
    int i = 0;
    while (i < MQ_OPEN_MAX && files[i].f) i++;
    if (i == MQ_OPEN_MAX) EN_ERREUR(EMFILE);
    mode_t mode = 0; struct mq_attr *a = NULL;
    if (drapeaux & O_CREAT) {
        va_list v; va_start(v, drapeaux); mode = va_arg(v, int); a = va_arg(v, struct mq_attr *); va_end(v);
        long maxmsg = a ? a->mq_maxmsg : 10, msgsize = a ? a->mq_msgsize : 8192;
        if (access(c, F_OK)) {
            if (maxmsg <= 0 || msgsize <= 0 || maxmsg > 0x10000 || msgsize > 0x100000) EN_ERREUR(EINVAL);
            size_t taille = sizeof(struct file_msg) + maxmsg * pas(msgsize);
            if (taille > 2 * 1024 * 1024) EN_ERREUR(ENOSPC);
            char t[PATH_MAX]; snprintf(t, sizeof t, "/dev/mqueue/.%d", (int)getpid());
            struct file_msg h; memset(&h, 0, sizeof h); h.maxmsg = maxmsg; h.msgsize = msgsize; h.mode = mode;
            int f = open(t, O_WRONLY | O_CREAT | O_TRUNC, mode | 0600);
            if (f < 0) return -1;
            write(f, &h, sizeof h); ftruncate(f, taille); close(f);
            int lie = link(t, c), err = errno;
            unlink(t);
            if (lie && (err != EEXIST || (drapeaux & O_EXCL))) EN_ERREUR(err);
        } else if (drapeaux & O_EXCL) EN_ERREUR(EEXIST);
    }
    int f = open(c, O_RDWR);
    if (f < 0) return -1;
    struct stat st; fstat(f, &st);
    void *m = mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0);
    close(f);
    if (m == MAP_FAILED) return -1;
    files[i].f = m; files[i].taille = st.st_size; files[i].flags = drapeaux;
    return i;
}
static struct file_msg *file_de(mqd_t q) { if (q < 0 || q >= MQ_OPEN_MAX || !files[q].f) { errno = EBADF; return NULL; } return files[q].f; }
int mq_close(mqd_t q)
{
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    if (f->notif_pid == getpid()) f->notif_pid = 0, f->notif_seq++;
    munmap(f, files[q].taille);
    files[q].f = NULL;
    return 0;
}
int mq_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/mqueue", nom, c);
    if (e) EN_ERREUR(e == EINVAL ? ENOENT : e);
    return unlink(c);
}
int mq_getattr(mqd_t q, struct mq_attr *a)
{
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    *a = (struct mq_attr){ files[q].flags & O_NONBLOCK, f->maxmsg, f->msgsize, f->nb };
    return 0;
}
int mq_setattr(mqd_t q, const struct mq_attr *a, struct mq_attr *avant)
{
    if (avant && mq_getattr(q, avant)) return -1;
    if (!file_de(q)) return -1;
    files[q].flags = (files[q].flags & ~O_NONBLOCK) | (a->mq_flags & O_NONBLOCK);
    return 0;
}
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
int mq_send(mqd_t q, const char *m, size_t n, unsigned prio) { return mq_timedsend(q, m, n, prio, NULL); }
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
ssize_t mq_receive(mqd_t q, char *m, size_t n, unsigned *prio) { return mq_timedreceive(q, m, n, prio, NULL); }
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
int aio_read(struct aiocb *c) { return demande(c, OP_LIRE, NULL); }
int aio_write(struct aiocb *c) { return demande(c, OP_ECRIRE, NULL); }
int aio_fsync(int op, struct aiocb *c)
{
    if (op != O_SYNC && op != O_DSYNC) EN_ERREUR(EINVAL);
    return demande(c, OP_SYNC, NULL);
}
int aio_error(const struct aiocb *c) { if (c->__magie != AIO_MAGIE) EN_ERREUR(EINVAL); return c->__erreur; }
ssize_t aio_return(struct aiocb *c)
{
    if (c->__magie != AIO_MAGIE) EN_ERREUR(EINVAL);
    if (c->__erreur == EINPROGRESS) return -1;       /* resultat indefini : errno intact */
    c->__magie = 0;                                  /* le resultat ne se reprend qu'une fois */
    if (c->__erreur) errno = c->__erreur;
    return c->__resultat;
}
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
int aio_suspend(const struct aiocb *const l[], int n, const struct timespec *delai)
{
    struct timespec fin, r;
    if (delai) {
        clock_gettime(CLOCK_MONOTONIC, &fin);
        fin.tv_sec += delai->tv_sec; fin.tv_nsec += delai->tv_nsec;
        if (fin.tv_nsec >= 1000000000) fin.tv_sec++, fin.tv_nsec -= 1000000000;
    }
    __point_annulation();
    for (;;) {
        u32 vu = __atomic_load_n(&achevees, __ATOMIC_SEQ_CST);
        for (int i = 0; i < n; i++) if (l[i] && l[i]->__erreur != EINPROGRESS) return 0;
        if (delai && !__reste(CLOCK_MONOTONIC, &fin, &r)) EN_ERREUR(EAGAIN);
        __entre_point();
        int e = __futex(&achevees, FUTEX_WAIT, vu, delai ? &r : NULL);
        __sort_point();
        if (e == -EINTR) EN_ERREUR(EINTR);
    }
}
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
void __aio_apres_fork(void) { memset(demandes, 0, sizeof demandes); verrou_aio = 0; travailleur = 0; }
