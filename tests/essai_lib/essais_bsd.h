/* essais des appels de sys/bsd, inclus par essai_lib.c (v, total et bons viennent de lui) */
#include <sys/unistd.h>
#include <sys/procctl.h>
#include <debogue.h>
#include <sys/ktrace.h>
#include <sys/umtx.h>
#include <pthread.h>
#include <sys/sysctl.h>
#include <sys/user.h>

static int fini_bien(pid_t p)
{
    int e = -1;
    return waitpid(p, &e, 0) == p && WIFEXITED(e) && !WEXITSTATUS(e);
}

static void essais_rfork(void)
{
    int t[2], d;
    char c = 0;
    errno = 0;
    v("rfork : RFFDG et RFCFDG", rfork(RFPROC | RFFDG | RFCFDG) == -1 && errno == EINVAL);
    v("rfork : table partagee refusee", rfork(RFPROC) == -1 && errno == EINVAL);
    v("rfork : drapeau inconnu", rfork(1 << 5) == -1 && errno == EINVAL);
    v("pipe", !pipe(t));
    fflush(stdout);
    pid_t p = rfork(RFPROC | RFFDG);
    if (!p) _exit(write(t[1], "f", 1) != 1);
    v("rfork RFFDG : descripteurs copies", p > 0 && fini_bien(p) && read(t[0], &c, 1) == 1 && c == 'f');
    p = rfork(RFPROC | RFCFDG);
    if (!p) _exit(fcntl(t[1], F_GETFD) != -1 || fcntl(1, F_GETFD) != -1);
    v("rfork RFCFDG : table vide", p > 0 && fini_bien(p));
    v("rfork RFCFDG : le pere garde les siens", write(t[1], "g", 1) == 1 && read(t[0], &c, 1) == 1 && c == 'g');
    p = rfork(RFPROC | RFFDG | RFNOWAIT);
    if (!p) {
        usleep(50000);
        c = getppid() == 1 ? 'o' : 'n';
        _exit(write(t[1], &c, 1) != 1);
    }
    v("rfork RFNOWAIT : pas de fils a attendre", p > 0 && waitpid(p, &d, 0) == -1 && errno == ECHILD);
    v("rfork RFNOWAIT : adopte par init", read(t[0], &c, 1) == 1 && c == 'o');
    p = fork();
    if (!p) _exit(!(!rfork(RFCFDG) && fcntl(0, F_GETFD) == -1));
    v("rfork sans RFPROC : ferme ses descripteurs", fini_bien(p));
    close(t[0]); close(t[1]);
}

static void essais_descripteurs(void)
{
    int a = open("/dev/null", O_RDONLY), b = dup(a), c = dup(a);
    errno = 0;
    v("close_range : plage", a > 2 && !close_range(a, b, 0) && fcntl(a, F_GETFD) == -1 && fcntl(b, F_GETFD) == -1
      && fcntl(c, F_GETFD) == 0);
    v("close_range : CLOEXEC", !close_range(c, ~0u, CLOSE_RANGE_CLOEXEC) && fcntl(c, F_GETFD) == FD_CLOEXEC);
    v("close_range : plage a l'envers", close_range(5, 4, 0) == -1 && errno == EINVAL);
    closefrom(c);
    v("closefrom", fcntl(c, F_GETFD) == -1 && fcntl(2, F_GETFD) >= 0);
    fflush(stdout);
    pid_t p = fork();
    if (!p) _exit(issetugid() || setuid(1000) || !issetugid());
    v("issetugid : apres un changement d'identite", fini_bien(p) && !issetugid());
}

static volatile sig_atomic_t recu;
static void note_signal(int s) { recu = s; }

static void essais_procctl(void)
{
    struct procctl_reaper_status e;
    int t[2], v1, v2;
    pid_t p, petit = 0;
    errno = 0;
    v("procctl : commande inconnue", procctl(P_PID, 0, 99, &v1) == -1 && errno == EINVAL);
    v("procctl : processus inconnu", procctl(P_PID, 30000, PROC_TRACE_STATUS, &v1) == -1 && errno == ESRCH);
    v("procctl : etat de depart", !procctl(P_PID, 0, PROC_REAP_STATUS, &e) && !(e.rs_flags & REAPER_STATUS_OWNED)
      && !procctl(P_PID, 0, PROC_TRACE_STATUS, &v1) && !v1
      && !procctl(P_PID, 0, PROC_NO_NEW_PRIVS_STATUS, &v2) && v2 == PROC_NO_NEW_PRIVS_DISABLE);
    v("faucheur : acquis", !procctl(P_PID, 0, PROC_REAP_ACQUIRE, NULL));
    v("faucheur : deja acquis", procctl(P_PID, 0, PROC_REAP_ACQUIRE, NULL) == -1 && errno == EBUSY);
    v("pipe", !pipe(t));
    fflush(stdout);
    p = fork();
    if (!p) {                           /* le fils laisse un petit-fils orphelin */
        pid_t q = fork();
        if (!q) { pause(); _exit(0); }
        _exit(write(t[1], &q, sizeof q) != sizeof q);
    }
    v("faucheur : fils termine", fini_bien(p) && read(t[0], &petit, sizeof petit) == sizeof petit);
    v("faucheur : etat", !procctl(P_PID, 0, PROC_REAP_STATUS, &e) && e.rs_flags & REAPER_STATUS_OWNED
      && e.rs_reaper == getpid() && e.rs_children == 1 && e.rs_descendants == 1);
    struct procctl_reaper_kill k = { SIGTERM, 0, 0, 0 };
    v("faucheur : tue les descendants", !procctl(P_PID, 0, PROC_REAP_KILL, &k) && k.rk_killed == 1 && k.rk_fpid == -1);
    int etat = 0;
    v("faucheur : recueille l'orphelin", waitpid(petit, &etat, 0) == petit && WIFSIGNALED(etat) && WTERMSIG(etat) == SIGTERM);
    v("faucheur : plus personne a tuer", procctl(P_PID, 0, PROC_REAP_KILL, &k) == -1 && errno == ESRCH);
    v("faucheur : rendu", !procctl(P_PID, 0, PROC_REAP_RELEASE, NULL));

    /* le signal a la mort du pere : le petit-fils l'ecrit dans le tube */
    fflush(stdout);
    p = fork();
    if (!p) {
        int pret[2];
        char c = 0;
        if (pipe(pret)) _exit(1);
        if (!fork()) {
            int s = SIGUSR1, lu = 0;
            sigset_t bloque, vide;
            signal(SIGUSR1, note_signal);
            sigemptyset(&vide); sigemptyset(&bloque); sigaddset(&bloque, SIGUSR1);
            sigprocmask(SIG_BLOCK, &bloque, NULL);
            procctl(P_PID, 0, PROC_PDEATHSIG_CTL, &s);
            procctl(P_PID, 0, PROC_PDEATHSIG_STATUS, &lu);
            if (write(pret[1], "p", 1) != 1) _exit(1);
            while (!recu) sigsuspend(&vide);
            c = lu == SIGUSR1 ? 'm' : 'n';
            _exit(write(t[1], &c, 1) != 1);
        }
        close(pret[1]);
        _exit(read(pret[0], &c, 1) != 1);
    }
    char c = 0;
    v("signal a la mort du pere", fini_bien(p) && read(t[0], &c, 1) == 1 && c == 'm');
    close(t[0]); close(t[1]);

    fflush(stdout);
    p = fork();
    if (!p) {
        int d = PROC_TRACE_CTL_DISABLE_EXEC, n = PROC_NO_NEW_PRIVS_ENABLE, n0 = PROC_NO_NEW_PRIVS_DISABLE;
        _exit(!(!procctl(P_PID, 0, PROC_TRACE_CTL, &d) && !procctl(P_PID, 0, PROC_TRACE_STATUS, &v1) && v1 == -1
                && syscall(SYS_ptrace, PT_TRACEME, 0, 0) == -1 && errno == EPERM
                && !procctl(P_PID, 0, PROC_NO_NEW_PRIVS_CTL, &n)
                && procctl(P_PID, 0, PROC_NO_NEW_PRIVS_CTL, &n0) == -1 && errno == EINVAL));
    }
    v("trace et privileges interdits", fini_bien(p));
    fflush(stdout);
    p = fork();
    if (!p) _exit(!(!setuid(1000) && procctl(P_PID, getppid(), PROC_TRACE_STATUS, &v1) == -1 && errno == EPERM));
    v("procctl : autre utilisateur refuse", fini_bien(p));
}

/* compte les enregistrements de chaque genre ; -1 si le fichier est abime */
static int ktr_lit(const char *nom, int nb[6], char *chemin, char *usager)
{
    int fd = open(nom, O_RDONLY), total = 0;
    struct ktr_header h;
    char d[256];
    memset(nb, 0, 6 * sizeof *nb);
    if (fd < 0) return -1;
    while (read(fd, &h, sizeof h) == sizeof h) {
        if (h.ktr_len < 0 || h.ktr_len > 256 || h.ktr_type < 1 || h.ktr_type > 5 || read(fd, d, h.ktr_len) != h.ktr_len) { total = -1; break; }
        nb[h.ktr_type]++, total++;
        if (h.ktr_type == KTR_NAMEI && h.ktr_len == 9 && !memcmp(d, "/dev/null", 9)) strcpy(chemin, "vu");
        if (h.ktr_type == KTR_USER && h.ktr_len == 4) memcpy(usager, d, 4);
    }
    close(fd);
    return total;
}

static void essais_ktrace(void)
{
    const char *f = "/tmp/essai.ktr";
    int nb[6], e = 0;
    char chemin[8] = "", usager[8] = "";
    unlink(f);
    errno = 0;
    v("ktrace : fichier absent", ktrace(f, KTROP_SET, KTRFAC_TOUS, getpid()) == -1 && errno == ENOENT);
    close(open(f, O_WRONLY | O_CREAT, 0600));
    v("ktrace : aucun point", ktrace(f, KTROP_SET, 0, getpid()) == -1 && errno == EINVAL);
    v("ktrace : processus inconnu", ktrace(f, KTROP_SET, KTRFAC_TOUS, 30000) == -1 && errno == ESRCH);
    v("utrace : sans trace", !utrace("abcd", 4) && utrace("", 1000) == -1 && errno == EINVAL);
    fflush(stdout);
    pid_t p = fork();
    if (!p) {
        if (ktrace(f, KTROP_SET, KTRFAC_TOUS | KTRFAC_INHERIT, getpid())) _exit(1);
        close(open("/dev/null", O_RDONLY));
        utrace("abcd", 4);
        signal(SIGUSR1, note_signal);
        raise(SIGUSR1);
        pid_t q = fork();               /* le petit-fils herite de la trace */
        if (!q) { utrace("efgh", 4); _exit(0); }
        _exit(!fini_bien(q));
    }
    v("ktrace : fils releve", fini_bien(p));
    v("ktrace : enregistrements", ktr_lit(f, nb, chemin, usager) > 0 && nb[KTR_SYSCALL] > 4 && nb[KTR_SYSRET] > 4);
    v("ktrace : chemin, signal, utrace", !strcmp(chemin, "vu") && nb[KTR_PSIG] >= 1 && nb[KTR_USER] == 2 && !memcmp(usager, "efgh", 4));

    /* un processus deja lance, puis arret */
    close(open(f, O_WRONLY | O_TRUNC));
    int aller[2], retour[2];
    char c = 0;
    v("pipe", !pipe(aller) && !pipe(retour));
    fflush(stdout);
    p = fork();
    if (!p) {
        while (read(aller[0], &c, 1) == 1 && c != 'f') { utrace("ijkl", 4); if (write(retour[1], &c, 1) != 1) break; }
        _exit(0);
    }
    v("ktrace : attacher", !ktrace(f, KTROP_SET, KTRFAC_USER, p));
    v("ktrace : releve d'un autre", write(aller[1], "a", 1) == 1 && read(retour[0], &c, 1) == 1
      && ktr_lit(f, nb, chemin, usager) == 1 && nb[KTR_USER] == 1);
    v("ktrace : arreter par fichier", !ktrace(f, KTROP_CLEARFILE, 0, 0) && write(aller[1], "b", 1) == 1
      && read(retour[0], &c, 1) == 1 && ktr_lit(f, nb, chemin, usager) == 1);
    v("ktrace : fin", write(aller[1], "f", 1) == 1 && waitpid(p, &e, 0) == p);
    fflush(stdout);
    p = fork();
    if (!p) _exit(!(!setuid(1000) && ktrace(NULL, KTROP_CLEAR, KTRFAC_TOUS, getppid()) == -1 && errno == EPERM));
    v("ktrace : autre utilisateur refuse", fini_bien(p));
    close(aller[0]); close(aller[1]); close(retour[0]); close(retour[1]);
    unlink(f);
}

static struct umutex um;
static volatile int sous_mutex;
static void *prend_mutex(void *arg)
{
    for (int i = 0; i < 20; i++) {
        if (_umtx_op(&um, UMTX_OP_MUTEX_LOCK, 0, NULL, NULL)) return arg;
        int lu = sous_mutex;
        sched_yield();                  /* sans le mutex, des increments se perdraient */
        sous_mutex = lu + 1;
        if (_umtx_op(&um, UMTX_OP_MUTEX_UNLOCK, 0, NULL, NULL)) return arg;
    }
    return NULL;
}

static unsigned int mot_prive;
static void *attend_mot(void *arg)
{
    while (__atomic_load_n(&mot_prive, __ATOMIC_SEQ_CST) == 0)
        if (_umtx_op(&mot_prive, UMTX_OP_WAIT_UINT_PRIVATE, 0, NULL, NULL)) return arg;
    return NULL;
}

static void essais_umtx(void)
{
    static unsigned int mot = 5;
    struct timespec court = { 0, 30000000 };
    void *rendu = &mot;
    pthread_t a, b;
    errno = 0;
    v("umtx : operation inconnue", _umtx_op(&mot, 99, 0, NULL, NULL) == -1 && errno == EINVAL);
    v("umtx : adresse", _umtx_op((void *)16, UMTX_OP_WAKE, 1, NULL, NULL) == -1 && errno == EFAULT);
    v("umtx : valeur differente", !_umtx_op(&mot, UMTX_OP_WAIT_UINT, 4, NULL, NULL));
    v("umtx : delai", _umtx_op(&mot, UMTX_OP_WAIT_UINT, 5, NULL, &court) == -1 && errno == ETIMEDOUT);

    um.m_owner = 0;
    v("umutex : libre", !_umtx_op(&um, UMTX_OP_MUTEX_TRYLOCK, 0, NULL, NULL) && um.m_owner != 0);
    v("umutex : deja pris", _umtx_op(&um, UMTX_OP_MUTEX_TRYLOCK, 0, NULL, NULL) == -1 && errno == EBUSY);
    v("umutex : interblocage", _umtx_op(&um, UMTX_OP_MUTEX_LOCK, 0, NULL, NULL) == -1 && errno == EDEADLK);
    v("umutex : rendu", !_umtx_op(&um, UMTX_OP_MUTEX_UNLOCK, 0, NULL, NULL) && um.m_owner == UMUTEX_UNOWNED);
    v("umutex : pas a soi", _umtx_op(&um, UMTX_OP_MUTEX_UNLOCK, 0, NULL, NULL) == -1 && errno == EPERM);
    sous_mutex = 0;
    void *ra = &mot, *rb = &mot;
    int cree = !pthread_create(&a, NULL, prend_mutex, &mot) && !pthread_create(&b, NULL, prend_mutex, &mot);
    if (cree) pthread_join(a, &ra), pthread_join(b, &rb);
    v("umutex : deux fils, aucun increment perdu", cree && !ra && !rb && sous_mutex == 40 && um.m_owner == 0);

    mot_prive = 0;
    cree = !pthread_create(&a, NULL, attend_mot, &mot);
    usleep(50000);
    __atomic_store_n(&mot_prive, 1, __ATOMIC_SEQ_CST);
    void *mots[1] = { &mot_prive };
    int reveil = !_umtx_op(mots, UMTX_OP_NWAKE_PRIVATE, 1, NULL, NULL);
    if (cree) pthread_join(a, &rendu);
    v("umtx : reveil d'un fil", cree && reveil && !rendu);

    /* semaphore dans une page partagee entre deux processus */
    struct _usem2 *s = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    s->_count = 0; s->_flags = USYNC_PROCESS_SHARED;
    v("usem : delai", _umtx_op(s, UMTX_OP_SEM2_WAIT, 0, NULL, &court) == -1 && errno == ETIMEDOUT);
    s->_count = 0;
    fflush(stdout);
    pid_t p = fork();
    if (!p) _exit(!(!_umtx_op(s, UMTX_OP_SEM2_WAIT, 0, NULL, NULL) && (s->_count & USEM_MAX_COUNT) == 1));
    while (!(__atomic_load_n(&s->_count, __ATOMIC_SEQ_CST) & USEM_HAS_WAITERS)) usleep(10000);
    __atomic_add_fetch(&s->_count, 1, __ATOMIC_SEQ_CST);
    v("usem : reveil", !_umtx_op(s, UMTX_OP_SEM2_WAKE, 0, NULL, NULL));
    v("usem : l'autre processus passe", fini_bien(p) && s->_count == 1);
    munmap(s, 4096);
}

static void essais_sysctl_bsd(void)
{
    int petit = 0;
    long grand = 0;
    char t[64], nom[64];
    size_t n = sizeof petit;
    errno = 0;
    v("sysctlbyname : int", !sysctlbyname("kern.maxfilesperproc", &petit, &n, NULL, 0) && petit == OPEN_MAX && n == 4);
    n = sizeof grand;
    v("sysctlbyname : long", !sysctlbyname("kern.argmax", &grand, &n, NULL, 0) && grand == ARG_MAX && n == 8);
    n = 0;
    v("sysctlbyname : place a prevoir", !sysctlbyname("kern.ostype", NULL, &n, NULL, 0) && n == 12);
    n = 4;
    v("sysctlbyname : place trop petite", sysctlbyname("kern.ostype", t, &n, NULL, 0) == -1 && errno == ENOMEM);
    v("sysctlbyname : nom inconnu", sysctlbyname("kern.absent", t, &n, NULL, 0) == -1 && errno == ENOENT);
    v("sysctlbyname : lecture seule", sysctlbyname("kern.hz", NULL, NULL, "1", 1) == -1 && errno == EPERM);
    n = sizeof nom;
    v("sysctlbyname : lire un texte", !sysctlbyname("kern.hostname", nom, &n, NULL, 0) && n == strlen(nom) + 1);
    n = sizeof t;
    v("sysctlbyname : changer", !sysctlbyname("kern.hostname", t, &n, "essai", 5) && !strcmp(t, nom));
    n = sizeof t;
    v("sysctlbyname : relire et remettre", !sysctlbyname("kern.hostname", t, &n, nom, strlen(nom)) && !strcmp(t, "essai"));
    n = sizeof t;
    v("sysctl : charge", !sysctlbyname("vm.loadavg", t, &n, NULL, 0) && strchr(t, '.') && strchr(t, ' '));
    n = sizeof t;
    v("sysctl : processeur", !sysctlbyname("hw.model", t, &n, NULL, 0) && t[0]);
}

static void essais_kinfo(void)
{
    static struct kinfo_vmentry z[64];
    static struct kinfo_file f[OPEN_MAX];
    static struct kinfo_sigact s[NSIG];
    struct kinfo_thread th[4];
    struct kinfo_proc k;
    errno = 0;
    v("kinfo : soi-meme", !kinfo_getproc(getpid(), &k) && k.ki_pid == getpid() && k.ki_ppid == getppid() && k.ki_stat == 'R'
      && k.ki_nthreads == 1 && !strcmp(k.ki_comm, "essai_lib"));
    v("kinfo : processus inconnu", kinfo_getproc(30000, &k) == -1 && errno == ESRCH);
    v("kinfo : fils d'execution", kinfo_getthreads(getpid(), th, 4) == 1 && th[0].kt_tid == getpid() && th[0].kt_stat == 'R');
    char *m = mmap(NULL, 8192, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int n = kinfo_getvmmap(getpid(), z, 64), programme = 0, pile = 0, projetee = 0;
    for (int i = 0; i < n && i < 64; i++) {
        programme |= z[i].kve_type == KVME_TYPE_PROGRAMME;
        pile |= z[i].kve_type == KVME_TYPE_PILE && (unsigned long)&n >= z[i].kve_start && (unsigned long)&n < z[i].kve_end;
        projetee |= z[i].kve_start == (unsigned long)m && z[i].kve_end == (unsigned long)m + 8192 && z[i].kve_protection == PROT_READ;
    }
    v("kinfo : memoire", programme && pile && projetee);
    munmap(m, 8192);
    int fd = open("/dev/null", O_WRONLY), vu = 0;
    n = kinfo_getfile(getpid(), f, OPEN_MAX);
    for (int i = 0; i < n; i++) vu |= f[i].kf_fd == fd && f[i].kf_type == KF_TYPE_CHR && (f[i].kf_flags & O_ACCMODE) == O_WRONLY;
    v("kinfo : descripteurs", fd >= 0 && vu);
    v("kinfo : compte sans ranger", kinfo_getfile(getpid(), NULL, 0) == n);
    close(fd);
    signal(SIGUSR2, SIG_IGN);
    v("kinfo : signaux", kinfo_getsigacts(getpid(), s, NSIG) == NSIG - 1 && s[SIGUSR2 - 1].ks_handler == 1);
    signal(SIGUSR2, SIG_DFL);
    fflush(stdout);
    pid_t p = fork();
    if (!p) _exit(!(!setuid(1000) && !kinfo_getproc(getppid(), &k)
                    && kinfo_getvmmap(getppid(), z, 64) == -1 && errno == EPERM));
    v("kinfo : autre utilisateur", fini_bien(p));
}
