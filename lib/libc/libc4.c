/* Memoire partagee et fils d'execution POSIX */
#include <libc.h>
#include <pthread.h>
#include <sys/mman.h>

/* ---------- projections ---------- */
void *mmap(void *a, size_t n, int prot, int drapeaux, int fd, off_t off)
{
    struct mmap_args m = { (u64)a, n, prot, drapeaux, fd, off };
    return (void *)syscall(SYS_mmap, (long)&m, 0, 0);
}
int munmap(void *a, size_t n) { return syscall(SYS_munmap, (long)a, n, 0); }
int mprotect(void *a, size_t n, int p) { return syscall(SYS_mprotect, (long)a, n, p); }
int msync(void *a, size_t n, int f) { __point_annulation(); return syscall(SYS_msync, (long)a, n, f); }
int mlock(const void *a, size_t n) { return syscall(SYS_mlock, (long)a, n, 0); }
int munlock(const void *a, size_t n) { return syscall(SYS_mlock, (long)a, n, 0); }
int mlockall(int f) { if (!f || (f & ~(MCL_CURRENT | MCL_FUTURE))) { errno = EINVAL; return -1; } return 0; }
int munlockall(void) { return 0; }
/* un objet partage est un fichier de /dev/shm */
int __nom_objet(const char *rep, const char *nom, char *chemin)
{
    if (strlen(nom) + strlen(rep) + 1 >= PATH_MAX) return ENAMETOOLONG;
    while (*nom == '/') nom++;
    if (!*nom || strchr(nom, '/') || !strcmp(nom, ".") || !strcmp(nom, "..")) return EINVAL;
    if (strlen(nom) > NAME_MAX) return ENAMETOOLONG;
    snprintf(chemin, PATH_MAX, "%s/%s", rep, nom);
    return 0;
}
/* seul le proprietaire (ou root) retire un objet nomme */
int __retire_objet(const char *chemin)
{
    struct stat s;
    if (!stat(chemin, &s) && geteuid() && s.st_uid != geteuid()) { errno = EACCES; return -1; }
    return unlink(chemin);
}
int posix_fadvise(int fd, off_t debut, off_t n, int conseil)
{
    struct stat s;
    if (fstat(fd, &s)) return EBADF;
    if (S_ISFIFO(s.st_mode)) return ESPIPE;
    return n < 0 || conseil < POSIX_FADV_NORMAL || conseil > POSIX_FADV_NOREUSE ? EINVAL : 0;
}
int posix_fallocate(int fd, off_t debut, off_t n)
{
    struct stat s; int avant = errno, e = 0, f = fcntl(fd, F_GETFL, 0);
    if (debut < 0 || n <= 0) e = EINVAL;
    else if (f < 0 || (f & O_ACCMODE) == O_RDONLY || fstat(fd, &s)) e = EBADF;
    else if (S_ISFIFO(s.st_mode)) e = ESPIPE;
    else if (!S_ISREG(s.st_mode)) e = ENODEV;
    else if (debut > 0x7fffffffffffL - n) e = EFBIG;
    else if (debut + n > s.st_size && ftruncate(fd, debut + n)) e = errno;
    errno = avant;
    return e;
}
int posix_madvise(void *a, size_t n, int conseil)
{
    int avant = errno, e = 0;
    if (conseil < POSIX_MADV_NORMAL || conseil > POSIX_MADV_DONTNEED) return EINVAL;
    if (n && msync(a, n, MS_ASYNC)) e = errno;
    errno = avant;
    return e;
}
int shm_open(const char *nom, int drapeaux, mode_t mode)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/shm", nom, c);
    if (!e && (drapeaux & O_ACCMODE) != O_RDONLY && (drapeaux & O_ACCMODE) != O_RDWR) e = EINVAL;
    if (e) { errno = e; return -1; }
    return open(c, drapeaux | O_CLOEXEC, mode);
}
int shm_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/shm", nom, c);
    if (e) { errno = e == EINVAL ? ENOENT : e; return -1; }
    return __retire_objet(c);
}

/* ---------- attente sur un mot (futex) ---------- */
int __futex(u32 *mot, int op, u32 val, const struct timespec *delai)
{
    long r;
    register const struct timespec *r10 __asm__("r10") = delai;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(SYS_futex), "D"(mot), "S"((long)op), "d"((long)val), "r"(r10) : "memory");
    return (int)r;
}
static void reveille(u32 *mot, int n) { __futex(mot, FUTEX_WAKE, n, NULL); }
/* temps restant jusqu'a l'echeance absolue ; 0 si elle est passee */
int __reste(int horloge, const struct timespec *echeance, struct timespec *r)
{
    struct timespec ici;
    clock_gettime(horloge, &ici);
    r->tv_sec = echeance->tv_sec - ici.tv_sec; r->tv_nsec = echeance->tv_nsec - ici.tv_nsec;
    if (r->tv_nsec < 0) r->tv_sec--, r->tv_nsec += 1000000000;
    return r->tv_sec > 0 || (r->tv_sec == 0 && r->tv_nsec > 0);
}
/* verrou interne a trois etats : 0 libre, 1 pris, 2 pris et attendu */
static u32 echange_si(u32 *m, u32 attendu, u32 neuf)
{
    __atomic_compare_exchange_n(m, &attendu, neuf, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return attendu;
}
/* 0, ETIMEDOUT ou EINVAL ; echeance NULL : sans limite */
static int prend_mot(u32 *m, const struct timespec *echeance)
{
    u32 c = echange_si(m, 0, 1);
    if (!c) return 0;
    if (c != 2) c = __atomic_exchange_n(m, 2, __ATOMIC_SEQ_CST);
    while (c) {
        struct timespec r, *d = NULL;
        if (echeance) {
            if (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000) return EINVAL;
            if (!__reste(CLOCK_REALTIME, echeance, &r)) return ETIMEDOUT;
            d = &r;
        }
        __futex(m, FUTEX_WAIT, 2, d);
        c = __atomic_exchange_n(m, 2, __ATOMIC_SEQ_CST);
    }
    return 0;
}
void __verrou(u32 *m) { prend_mot(m, NULL); }
void __deverrou(u32 *m) { if (__atomic_exchange_n(m, 0, __ATOMIC_SEQ_CST) == 2) reveille(m, 1); }

/* ---------- fils ---------- */
#define SIGANNULE 33
#define NCLES 128
struct __fil {
    struct __fil *soi;             /* %fs:0 */
    int erreur;                    /* errno */
    int tid;                       /* 0 une fois le fil disparu (mis par le noyau) */
    void *(*depart)(void *); void *arg, *retour;
    volatile u32 detache, fini, joint;
    volatile int annule, etat_annul, type_annul, dans_point;
    struct __nettoyage *nettoyage;
    void *valeurs[NCLES];
    void *projection; size_t taille;            /* pile a rendre */
    int explicite, politique, prio;
    unsigned long robustes;                     /* mutex robustes tenus, lus par le noyau */
    sigset_t masque;
};
static struct __fil principal = { .soi = &principal };
static struct __fil *vivants[128];
static u32 liste;                  /* protege vivants[] */
static int nb_fils = 1;

int *__errno_location(void)
{
    struct __fil *f;
    __asm__("mov %%fs:0,%0" : "=r"(f));
    return &f->erreur;
}
pthread_t pthread_self(void) { struct __fil *f; __asm__("mov %%fs:0,%0" : "=r"(f)); return (pthread_t)f; }
#define MOI ((struct __fil *)pthread_self())
int pthread_equal(pthread_t a, pthread_t b) { return a == b; }
void __init_fil(void)
{
    __brut(SYS_fil_tls, (long)&principal, 0, 0);
    principal.tid = (int)__brut(SYS_gettid, 0, 0, 0);
    vivants[0] = &principal;
}
/* dans le fils d'un fork il ne reste qu'un fil */
void __fils_apres_fork(void)
{
    struct __fil *m = MOI;
    m->tid = (int)__brut(SYS_gettid, 0, 0, 0);
    memset(vivants, 0, sizeof vivants); vivants[0] = m; nb_fils = 1; liste = 0;
}
static int connu(struct __fil *f)
{
    for (int i = 0; i < 128; i++) if (vivants[i] == f && f) return 1;
    return 0;
}
static void oublie(struct __fil *f) { for (int i = 0; i < 128; i++) if (vivants[i] == f) vivants[i] = NULL; }
static void rend(struct __fil *f) { if (f->projection) munmap(f->projection, f->taille); }
/* les fils detaches termines rendent leur pile au prochain pthread_create */
static void ramasse(void)
{
    for (int i = 0; i < 128; i++) {
        struct __fil *f = vivants[i];
        if (f && f->fini && f->detache && !f->tid) { vivants[i] = NULL; rend(f); }
    }
}

/* cles de donnees propres a chaque fil */
static struct { int prise; void (*fin)(void *); } cles[NCLES];
int pthread_key_create(pthread_key_t *k, void (*fin)(void *))
{
    for (int i = 0; i < NCLES; i++) if (!cles[i].prise) {
        cles[i].prise = 1; cles[i].fin = fin; *k = i;
        for (int j = 0; j < 128; j++) if (vivants[j]) vivants[j]->valeurs[i] = NULL;
        return 0;
    }
    return EAGAIN;
}
int pthread_key_delete(pthread_key_t k) { if (k >= NCLES || !cles[k].prise) return EINVAL; cles[k].prise = 0; return 0; }
int pthread_setspecific(pthread_key_t k, const void *v)
{
    if (k >= NCLES || !cles[k].prise) return EINVAL;
    MOI->valeurs[k] = (void *)v;
    return 0;
}
void *pthread_getspecific(pthread_key_t k) { return k < NCLES && cles[k].prise ? MOI->valeurs[k] : NULL; }

void __pousse_nettoyage(struct __nettoyage *n) { n->suiv = MOI->nettoyage; MOI->nettoyage = n; }
void __tire_nettoyage(struct __nettoyage *n, int executer) { MOI->nettoyage = n->suiv; if (executer) n->f(n->arg); }

void pthread_exit(void *v)
{
    struct __fil *m = MOI;
    m->etat_annul = PTHREAD_CANCEL_DISABLE; m->retour = v;
    while (m->nettoyage) { struct __nettoyage *n = m->nettoyage; m->nettoyage = n->suiv; n->f(n->arg); }
    for (int tour = 0, encore = 1; tour < 4 && encore; tour++) {
        encore = 0;
        for (int i = 0; i < NCLES; i++) if (cles[i].prise && cles[i].fin && m->valeurs[i]) {
            void *x = m->valeurs[i]; m->valeurs[i] = NULL; encore = 1; cles[i].fin(x);
        }
    }
    __verrou(&liste);
    int dernier = --nb_fils == 0;
    m->fini = 1;
    __deverrou(&liste);
    if (dernier) exit(0);
    sigset_t tout = ~0UL;
    __brut(SYS_sigprocmask, SIG_BLOCK, (long)&tout, 0);
    for (;;) __brut(SYS_fil_fin, (long)&m->tid, 0, 0);
}
static void depart(struct __fil *f)
{
    if (f->explicite) { struct sched_param p = { f->prio }; pthread_setschedparam((pthread_t)f, f->politique, &p); }
    __brut(SYS_sigprocmask, SIG_SETMASK, (long)&f->masque, 0);
    pthread_exit(f->depart(f->arg));
}

/* annulation : un signal reserve interrompt le fil vise */
static void annulation(int s)
{
    struct __fil *m = MOI;
    if (m->annule && m->etat_annul == PTHREAD_CANCEL_ENABLE && (m->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS || m->dans_point))
        pthread_exit(PTHREAD_CANCELED);
}
void __point_annulation(void)
{
    struct __fil *m = MOI;
    if (m->annule && m->etat_annul == PTHREAD_CANCEL_ENABLE) pthread_exit(PTHREAD_CANCELED);
}
/* autour d'un appel bloquant : l'annulation recue pendant l'attente agit aussitot */
void __entre_point(void) { MOI->dans_point++; __point_annulation(); }
void __sort_point(void) { MOI->dans_point--; }
void pthread_testcancel(void) { __point_annulation(); }
int pthread_cancel(pthread_t t)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    f->annule = 1;
    if (f == MOI) { if (f->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation(); return 0; }
    __brut(SYS_tkill, f->tid, SIGANNULE, 0);
    return 0;
}
int pthread_setcancelstate(int e, int *avant)
{
    if (e != PTHREAD_CANCEL_ENABLE && e != PTHREAD_CANCEL_DISABLE) return EINVAL;
    struct __fil *m = MOI;
    if (avant) *avant = m->etat_annul;
    m->etat_annul = e;
    if (m->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation();
    return 0;
}
int pthread_setcanceltype(int t, int *avant)
{
    if (t != PTHREAD_CANCEL_DEFERRED && t != PTHREAD_CANCEL_ASYNCHRONOUS) return EINVAL;
    struct __fil *m = MOI;
    if (avant) *avant = m->type_annul;
    m->type_annul = t;
    if (t == PTHREAD_CANCEL_ASYNCHRONOUS) __point_annulation();
    return 0;
}

/* ---------- attributs et creation ---------- */
#define PILE_DEFAUT (128 * 1024)
int pthread_attr_init(pthread_attr_t *a)
{
    *a = (pthread_attr_t){ 0, PTHREAD_INHERIT_SCHED, SCHED_OTHER, { 0 }, PILE_DEFAUT, PAGE_TAILLE, NULL, 1 };
    return 0;
}
int pthread_attr_destroy(pthread_attr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
#define ATTR(nom, champ, type, bon) \
    int pthread_attr_set##nom(pthread_attr_t *a, type v) { if (!(bon)) return EINVAL; a->champ = v; return 0; } \
    int pthread_attr_get##nom(const pthread_attr_t *a, type *v) { *v = a->champ; return 0; }
ATTR(detachstate, detache, int, v == 0 || v == 1)
ATTR(stacksize, pile_taille, size_t, v >= PTHREAD_STACK_MIN && v <= 0x1000000)
ATTR(guardsize, garde, size_t, v <= 0x100000)
ATTR(inheritsched, herite, int, v == 0 || v == 1)
ATTR(schedpolicy, politique, int, v >= SCHED_OTHER && v <= SCHED_RR)
ATTR(stackaddr, pile, void *, 1)
int pthread_attr_setstack(pthread_attr_t *a, void *p, size_t n)
{
    if (n < PTHREAD_STACK_MIN) return EINVAL;
    a->pile = p; a->pile_taille = n;
    return 0;
}
int pthread_attr_getstack(const pthread_attr_t *a, void **p, size_t *n) { *p = a->pile; *n = a->pile_taille; return 0; }
int pthread_attr_setschedparam(pthread_attr_t *a, const struct sched_param *p)
{
    if (p->sched_priority < 0 || p->sched_priority > 99) return EINVAL;
    a->param = *p;
    return 0;
}
int pthread_attr_getschedparam(const pthread_attr_t *a, struct sched_param *p) { *p = a->param; return 0; }
int pthread_attr_setscope(pthread_attr_t *a, int s) { return s == PTHREAD_SCOPE_SYSTEM ? 0 : s == PTHREAD_SCOPE_PROCESS ? ENOTSUP : EINVAL; }
int pthread_attr_getscope(const pthread_attr_t *a, int *s) { *s = PTHREAD_SCOPE_SYSTEM; return 0; }

static void installe_annulation(void)
{
    static int fait;
    if (fait) return;
    struct sigaction a = { annulation, 0, 0, 0 };
    sigaction(SIGANNULE, &a, NULL);
    fait = 1;
}
int pthread_create(pthread_t *id, const pthread_attr_t *a, void *(*fn)(void *), void *arg)
{
    pthread_attr_t d;
    if (!a) pthread_attr_init(&d), a = &d;
    else if (!a->initialise) return EINVAL;
    if (a->herite == PTHREAD_EXPLICIT_SCHED) {
        int p = a->param.sched_priority;
        if (a->politique == SCHED_OTHER ? p != 0 : p < 1 || p > 99) return EINVAL;
        if (a->politique != SCHED_OTHER && geteuid()) return EPERM;
    }
    installe_annulation();
    __verrou(&liste); ramasse(); __deverrou(&liste);
    size_t struct_t = (sizeof(struct __fil) + 63) & ~63UL;
    size_t total = a->pile ? struct_t : ((a->garde + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1)) + ((a->pile_taille + struct_t + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1));
    int avant = errno;
    char *m = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    errno = avant;
    if (m == MAP_FAILED) return EAGAIN;
    if (!a->pile && a->garde) mprotect(m, (a->garde + PAGE_TAILLE - 1) & ~(size_t)(PAGE_TAILLE - 1), PROT_NONE);
    struct __fil *f = (struct __fil *)(m + total - struct_t);
    f->soi = f; f->depart = fn; f->arg = arg; f->projection = m; f->taille = total;
    f->detache = a->detache; f->explicite = a->herite == PTHREAD_EXPLICIT_SCHED; f->politique = a->politique; f->prio = a->param.sched_priority;
    __brut(SYS_sigprocmask, SIG_BLOCK, 0, (long)&f->masque);
    u64 sommet = a->pile ? (u64)a->pile + a->pile_taille : (u64)f;
    struct fil_args args = { (void (*)(void *))depart, f, (void *)((sommet & ~15UL) - 8), f };
    __verrou(&liste);
    int i = 0;
    while (i < 128 && vivants[i]) i++;
    if (i == 128) { __deverrou(&liste); rend(f); return EAGAIN; }
    vivants[i] = f; nb_fils++;
    *id = (pthread_t)f;
    sigset_t tout = ~0UL, ancien;
    __brut(SYS_sigprocmask, SIG_BLOCK, (long)&tout, (long)&ancien);    /* le fils pose son masque lui-meme */
    long r = __brut(SYS_fil_cree, (long)&args, (long)&f->tid, 0);
    __brut(SYS_sigprocmask, SIG_SETMASK, (long)&ancien, 0);
    if (r < 0) { vivants[i] = NULL; nb_fils--; __deverrou(&liste); rend(f); return r == -EINVAL ? EINVAL : EAGAIN; }
    __deverrou(&liste);
    return 0;
}
static void abandonne_join(void *f) { ((struct __fil *)f)->joint = 0; }
int pthread_join(pthread_t t, void **retour)
{
    struct __fil *f = (struct __fil *)t, *m = MOI;
    __point_annulation();
    __verrou(&liste);
    int e = !connu(f) ? ESRCH : f == m ? EDEADLK : f->detache || f->joint ? EINVAL : 0;
    if (!e) f->joint = 1;
    __deverrou(&liste);
    if (e) return e;
    pthread_cleanup_push(abandonne_join, f);
    __entre_point();
    int tid;
    while ((tid = __atomic_load_n(&f->tid, __ATOMIC_SEQ_CST))) __futex((u32 *)&f->tid, FUTEX_WAIT, tid, NULL);
    __sort_point();
    pthread_cleanup_pop(0);
    if (retour) *retour = f->retour;
    __verrou(&liste); oublie(f); __deverrou(&liste);
    rend(f);
    return 0;
}
int pthread_detach(pthread_t t)
{
    struct __fil *f = (struct __fil *)t;
    __verrou(&liste);
    int e = !connu(f) ? ESRCH : f->detache || f->joint ? EINVAL : 0;
    if (!e) f->detache = 1;
    __deverrou(&liste);
    return e;
}
int pthread_kill(pthread_t t, int s)
{
    struct __fil *f = (struct __fil *)t;
    if (s < 0 || s >= NSIG || s == SIGANNULE) return EINVAL;
    if (!connu(f)) return ESRCH;
    if (f->fini) return 0;
    long r = __brut(SYS_tkill, f->tid, s, 0);
    return r < 0 ? (int)-r : 0;
}
int pthread_sigmask(int comment, const sigset_t *e, sigset_t *s) { return sigprocmask(comment, e, s) ? errno : 0; }

int pthread_setschedparam(pthread_t t, int pol, const struct sched_param *p)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    if (pol < 0) return EINVAL;
    long r = __brut(SYS_fil_sched, f->tid, pol, p->sched_priority);
    return r < 0 ? (int)-r : 0;
}
int pthread_getschedparam(pthread_t t, int *pol, struct sched_param *p)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    long r = __brut(SYS_fil_sched, f->tid, -1, 0);
    if (r < 0) return (int)-r;
    *pol = r & 255; p->sched_priority = (int)(r >> 8);
    return 0;
}
int pthread_setschedprio(pthread_t t, int prio)
{
    int pol; struct sched_param p;
    int e = pthread_getschedparam(t, &pol, &p);
    if (e) return e;
    p.sched_priority = prio;
    return pthread_setschedparam(t, pol, &p);
}
int pthread_getcpuclockid(pthread_t t, clockid_t *h)
{
    struct __fil *f = (struct __fil *)t;
    if (!connu(f) || f->fini) return ESRCH;
    *h = 1000 + f->tid;
    return 0;
}
static int concurrence;
int pthread_getconcurrency(void) { return concurrence; }
int pthread_setconcurrency(int n) { if (n < 0) return EINVAL; concurrence = n; return 0; }

/* ---------- once et fork ---------- */
static void once_abandon(void *o) { __atomic_store_n((u32 *)o, 0, __ATOMIC_SEQ_CST); reveille(o, 128); }
int pthread_once(pthread_once_t *o, void (*f)(void))
{
    for (;;) {
        u32 c = echange_si(o, 0, 1);
        if (c == 2) return 0;
        if (!c) break;
        __futex(o, FUTEX_WAIT, 1, NULL);
    }
    pthread_cleanup_push(once_abandon, o);
    f();
    pthread_cleanup_pop(0);
    __atomic_store_n(o, 2, __ATOMIC_SEQ_CST);
    reveille(o, 128);
    return 0;
}
static struct { void (*avant)(void), (*pere)(void), (*fils)(void); } crochets[32];
static int ncrochets;
int pthread_atfork(void (*a)(void), void (*p)(void), void (*f)(void))
{
    if (ncrochets == 32) return ENOMEM;
    crochets[ncrochets].avant = a; crochets[ncrochets].pere = p; crochets[ncrochets++].fils = f;
    return 0;
}
void __crochets_fork(int phase)         /* 0 avant, 1 dans le pere, 2 dans le fils */
{
    if (!phase) { for (int i = ncrochets - 1; i >= 0; i--) if (crochets[i].avant) crochets[i].avant(); }
    else for (int i = 0; i < ncrochets; i++) { void (*f)(void) = phase == 1 ? crochets[i].pere : crochets[i].fils; if (f) f(); }
}

/* ---------- mutex ---------- */
int pthread_mutexattr_init(pthread_mutexattr_t *a) { *a = (pthread_mutexattr_t){ 0, 0, 0, 99, 1 }; return 0; }
int pthread_mutexattr_destroy(pthread_mutexattr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
#define MATTR(nom, champ, bon) \
    int pthread_mutexattr_set##nom(pthread_mutexattr_t *a, int v) { if (!a->initialise || !(bon)) return EINVAL; a->champ = v; return 0; } \
    int pthread_mutexattr_get##nom(const pthread_mutexattr_t *a, int *v) { if (!a->initialise) return EINVAL; *v = a->champ; return 0; }
MATTR(type, type, v >= 0 && v <= 2)
MATTR(pshared, pshared, v == 0 || v == 1)
MATTR(protocol, protocole, v >= 0 && v <= 2)
MATTR(prioceiling, plafond, v >= 1 && v <= 99)
MATTR(robust, robuste, v == PTHREAD_MUTEX_STALLED || v == PTHREAD_MUTEX_ROBUST)
int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
    if (a && !a->initialise) return EINVAL;
    *m = (pthread_mutex_t){ 0, a ? a->type : 0, a ? a->pshared : 0, a ? a->protocole : 0, a ? a->plafond : 0, 0, 0 };
    m->robuste = a ? a->robuste : 0;
    return 0;
}
int pthread_mutex_destroy(pthread_mutex_t *m) { if (m->mot) return EBUSY; m->type = -1; return 0; }
/* mutex robustes : chaque fil tient la liste de ceux qu'il a pris ; le noyau la parcourt s'il disparait */
static void liste_robuste(void)
{
    struct __fil *f = MOI;
    /* apres fork, la liste heritee designe des mutex tenus par le pere */
    if (f->robustes && ((pthread_mutex_t *)(f->robustes - __builtin_offsetof(pthread_mutex_t, maillon)))->proprio != f->tid) f->robustes = 0;
    __brut(SYS_set_robust_list, (long)&f->robustes, 0, 0);
}
static int robuste_pris(pthread_mutex_t *m, int tid)
{
    if (m->incoherent == 2) { __deverrou(&m->mot); return ENOTRECOVERABLE; }
    m->proprio = tid; m->compte = 1;
    m->maillon.ecart = (int)((char *)&m->maillon - (char *)&m->mot);
    m->maillon.suiv = MOI->robustes; MOI->robustes = (unsigned long)&m->maillon;
    if (m->maillon.mort) { m->maillon.mort = 0; m->incoherent = 1; }
    return m->incoherent ? EOWNERDEAD : 0;
}
int pthread_mutex_consistent(pthread_mutex_t *m)
{
    if (!m->robuste || m->incoherent != 1 || m->proprio != MOI->tid) return EINVAL;
    m->incoherent = 0;
    return 0;
}
static int prend_mutex(pthread_mutex_t *m, const struct timespec *echeance)
{
    if (m->type < 0) return EINVAL;
    int tid = MOI->tid;
    if ((m->type != PTHREAD_MUTEX_NORMAL || m->robuste) && m->mot && m->proprio == tid) {
        if (m->type == PTHREAD_MUTEX_NORMAL) return EDEADLK;
        if (m->type == PTHREAD_MUTEX_ERRORCHECK) return EDEADLK;
        m->compte++;
        return 0;
    }
    if (m->robuste) {
        if (m->incoherent == 2) return ENOTRECOVERABLE;
        liste_robuste();
    }
    int e = prend_mot(&m->mot, echeance);
    if (!e && m->robuste) return robuste_pris(m, tid);
    if (!e) m->proprio = tid, m->compte = 1;
    return e;
}
int pthread_mutex_lock(pthread_mutex_t *m) { return prend_mutex(m, NULL); }
int pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *t) { return prend_mutex(m, t); }
int pthread_mutex_trylock(pthread_mutex_t *m)
{
    if (m->type < 0) return EINVAL;
    int tid = MOI->tid;
    if (m->robuste) {
        if (m->incoherent == 2) return ENOTRECOVERABLE;
        liste_robuste();
    }
    if (!echange_si(&m->mot, 0, 1)) { if (m->robuste) return robuste_pris(m, tid); m->proprio = tid; m->compte = 1; return 0; }
    if (m->type == PTHREAD_MUTEX_RECURSIVE && m->proprio == tid) { m->compte++; return 0; }
    return EBUSY;
}
int pthread_mutex_unlock(pthread_mutex_t *m)
{
    if (m->type < 0) return EINVAL;
    if (m->type != PTHREAD_MUTEX_NORMAL || m->robuste) {
        if (!m->mot || m->proprio != MOI->tid) return EPERM;
        if (--m->compte) return 0;
    }
    if (m->robuste) {
        unsigned long *p = &MOI->robustes;
        while (*p && *p != (unsigned long)&m->maillon) p = &((struct maillon_robuste *)*p)->suiv;
        if (*p) *p = m->maillon.suiv;
        if (m->incoherent) {                /* rendu sans pthread_mutex_consistent : inutilisable */
            m->incoherent = 2; m->proprio = 0;
            __atomic_store_n(&m->mot, 0, __ATOMIC_SEQ_CST);
            reveille(&m->mot, 1000);
            return 0;
        }
    }
    m->proprio = 0;
    __deverrou(&m->mot);
    return 0;
}
int pthread_mutex_getprioceiling(const pthread_mutex_t *m, int *p) { *p = m->plafond; return 0; }
int pthread_mutex_setprioceiling(pthread_mutex_t *m, int p, int *avant)
{
    if (p < 1 || p > 99) return EINVAL;
    int e = pthread_mutex_lock(m);
    if (e) return e;
    if (avant) *avant = m->plafond;
    m->plafond = p;
    return pthread_mutex_unlock(m);
}

/* ---------- variables de condition ---------- */
int pthread_condattr_init(pthread_condattr_t *a) { *a = (pthread_condattr_t){ CLOCK_REALTIME, 0, 1 }; return 0; }
int pthread_condattr_destroy(pthread_condattr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
int pthread_condattr_setclock(pthread_condattr_t *a, clockid_t h) { if (h != CLOCK_REALTIME && h != CLOCK_MONOTONIC) return EINVAL; a->horloge = h; return 0; }
int pthread_condattr_getclock(const pthread_condattr_t *a, clockid_t *h) { *h = a->horloge; return 0; }
int pthread_condattr_setpshared(pthread_condattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
int pthread_condattr_getpshared(const pthread_condattr_t *a, int *v) { *v = a->pshared; return 0; }
int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)
{
    if (a && !a->initialise) return EINVAL;
    *c = (pthread_cond_t){ 0, 0, a ? a->horloge : CLOCK_REALTIME, a ? a->pshared : 0 };
    return 0;
}
int pthread_cond_destroy(pthread_cond_t *c) { return c->attentes ? EBUSY : 0; }
static int attend_cond(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *echeance)
{
    if (echeance && (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000)) return EINVAL;
    __point_annulation();
    u32 vu = c->seq, compte = m->compte;
    __atomic_add_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST);
    if (m->type != PTHREAD_MUTEX_NORMAL) m->compte = 1;
    int e = pthread_mutex_unlock(m);
    if (e) { __atomic_sub_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST); return e; }
    struct __fil *moi = MOI;
    while (__atomic_load_n(&c->seq, __ATOMIC_SEQ_CST) == vu) {
        if (moi->annule && moi->etat_annul == PTHREAD_CANCEL_ENABLE) break;
        /* attente bornee : une annulation arrivee juste avant de dormir est revue */
        struct timespec r = { 0, 50000000 }, reste;
        if (echeance) {
            if (!__reste(c->horloge, echeance, &reste)) { e = ETIMEDOUT; break; }
            if (!reste.tv_sec && reste.tv_nsec < r.tv_nsec) r = reste;
        }
        if (__futex(&c->seq, FUTEX_WAIT, vu, &r) == -EINTR) break;     /* reveil intempestif permis */
    }
    __atomic_sub_fetch(&c->attentes, 1, __ATOMIC_SEQ_CST);
    prend_mot(&m->mot, NULL);
    m->proprio = moi->tid; m->compte = compte;
    __point_annulation();
    return e;
}
int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) { return attend_cond(c, m, NULL); }
int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *t) { return attend_cond(c, m, t); }
static int signale(pthread_cond_t *c, int n) { __atomic_add_fetch(&c->seq, 1, __ATOMIC_SEQ_CST); if (c->attentes) reveille(&c->seq, n); return 0; }
int pthread_cond_signal(pthread_cond_t *c) { return signale(c, 1); }
int pthread_cond_broadcast(pthread_cond_t *c) { return signale(c, 128); }

/* ---------- verrous lecteurs-redacteur ---------- */
int pthread_rwlockattr_init(pthread_rwlockattr_t *a) { *a = (pthread_rwlockattr_t){ 0, 1 }; return 0; }
int pthread_rwlockattr_destroy(pthread_rwlockattr_t *a) { if (!a->initialise) return EINVAL; a->initialise = 0; return 0; }
int pthread_rwlockattr_setpshared(pthread_rwlockattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
int pthread_rwlockattr_getpshared(const pthread_rwlockattr_t *a, int *v) { *v = a->pshared; return 0; }
int pthread_rwlock_init(pthread_rwlock_t *l, const pthread_rwlockattr_t *a) { *l = (pthread_rwlock_t){ 0, 0, 0, 0, 0, a ? a->pshared : 0 }; return 0; }
int pthread_rwlock_destroy(pthread_rwlock_t *l) { return l->lecteurs || l->ecrivain ? EBUSY : 0; }
/* les redacteurs en attente passent devant les nouveaux lecteurs */
static int prend_rw(pthread_rwlock_t *l, int ecriture, int essai, const struct timespec *echeance)
{
    int tid = MOI->tid, e = 0, inscrit = 0;
    __verrou(&l->mot);
    for (;;) {
        if (l->ecrivain == tid) { e = EDEADLK; break; }
        if (ecriture ? !l->ecrivain && !l->lecteurs : !l->ecrivain && !l->attente_e) {
            if (ecriture) l->ecrivain = tid; else l->lecteurs++;
            break;
        }
        if (essai) { e = EBUSY; break; }
        struct timespec r, *d = NULL;
        if (echeance) {
            if (echeance->tv_nsec < 0 || echeance->tv_nsec >= 1000000000) { e = EINVAL; break; }
            if (!__reste(CLOCK_REALTIME, echeance, &r)) { e = ETIMEDOUT; break; }
            d = &r;
        }
        if (ecriture && !inscrit) inscrit = 1, l->attente_e++;
        u32 vu = l->seq;
        __deverrou(&l->mot);
        __futex(&l->seq, FUTEX_WAIT, vu, d);
        __verrou(&l->mot);
    }
    if (inscrit) l->attente_e--;
    if (e && inscrit) l->seq++, reveille(&l->seq, 128);
    __deverrou(&l->mot);
    return e;
}
int pthread_rwlock_rdlock(pthread_rwlock_t *l) { return prend_rw(l, 0, 0, NULL); }
int pthread_rwlock_tryrdlock(pthread_rwlock_t *l) { return prend_rw(l, 0, 1, NULL); }
int pthread_rwlock_timedrdlock(pthread_rwlock_t *l, const struct timespec *t) { return prend_rw(l, 0, 0, t); }
int pthread_rwlock_wrlock(pthread_rwlock_t *l) { return prend_rw(l, 1, 0, NULL); }
int pthread_rwlock_trywrlock(pthread_rwlock_t *l) { return prend_rw(l, 1, 1, NULL); }
int pthread_rwlock_timedwrlock(pthread_rwlock_t *l, const struct timespec *t) { return prend_rw(l, 1, 0, t); }
int pthread_rwlock_unlock(pthread_rwlock_t *l)
{
    __verrou(&l->mot);
    if (l->ecrivain) l->ecrivain = 0; else if (l->lecteurs) l->lecteurs--;
    l->seq++;
    __deverrou(&l->mot);
    reveille(&l->seq, 128);
    return 0;
}

/* ---------- barrieres et verrous actifs ---------- */
int pthread_barrierattr_init(pthread_barrierattr_t *a) { a->pshared = 0; return 0; }
int pthread_barrierattr_destroy(pthread_barrierattr_t *a) { return 0; }
int pthread_barrierattr_setpshared(pthread_barrierattr_t *a, int v) { if (v != 0 && v != 1) return EINVAL; a->pshared = v; return 0; }
int pthread_barrierattr_getpshared(const pthread_barrierattr_t *a, int *v) { *v = a->pshared; return 0; }
int pthread_barrier_init(pthread_barrier_t *b, const pthread_barrierattr_t *a, unsigned n)
{
    if (!n) return EINVAL;
    if (b->total == n && b->arrives) return EBUSY;
    *b = (pthread_barrier_t){ 0, 0, n, 0, 0, a ? a->pshared : 0 };
    return 0;
}
int pthread_barrier_destroy(pthread_barrier_t *b) { return b->arrives ? EBUSY : 0; }
int pthread_barrier_wait(pthread_barrier_t *b)
{
    __verrou(&b->mot);
    if (++b->arrives == b->total) {
        b->arrives = 0; b->tour++;
        __deverrou(&b->mot);
        reveille(&b->tour, 128);
        return PTHREAD_BARRIER_SERIAL_THREAD;
    }
    u32 tour = b->tour;
    __deverrou(&b->mot);
    while (__atomic_load_n(&b->tour, __ATOMIC_SEQ_CST) == tour) __futex(&b->tour, FUTEX_WAIT, tour, NULL);
    return 0;
}
int pthread_spin_init(pthread_spinlock_t *s, int p) { s->mot = 0; return 0; }
int pthread_spin_destroy(pthread_spinlock_t *s) { return s->mot ? EBUSY : 0; }
int pthread_spin_lock(pthread_spinlock_t *s) { prend_mot(&s->mot, NULL); return 0; }
int pthread_spin_trylock(pthread_spinlock_t *s) { return echange_si(&s->mot, 0, 1) ? EBUSY : 0; }
int pthread_spin_unlock(pthread_spinlock_t *s) { __deverrou(&s->mot); return 0; }
