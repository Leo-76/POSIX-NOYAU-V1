/* ---------- memoire partagee et fils d'execution ---------- */
#include <pthread.h>
#include <sys/mman.h>
#define PROJ(n, p, d, f) mmap(0, n, p, d, f, 0)
static void m_anonyme(void)
{
    char *a = PROJ(8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1);
    int *b = PROJ(4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1);
    VRAI(a != MAP_FAILED && b != MAP_FAILED && a[5000] == 0);
    a[0] = 1;
    pid_t p = fork();
    if (!p) { a[0] = 2; *b = 7; _exit(0); }
    waitpid(p, 0, 0);
    VRAI(a[0] == 1 && *b == 7);
    VRAI(!munmap(a, 8192));
    ERREUR(msync(a, 4096, MS_SYNC), ENOMEM);
    VRAI(PROJ(0, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1) == MAP_FAILED && errno == EINVAL);
}
static void faute_lecture_seule(void) { char *a = PROJ(4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1); a[0] = 1; }
static void faute_sans_droit(void) { volatile char *a = PROJ(4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1); mprotect((void *)a, 4096, PROT_NONE); (void)a[0]; }
static void faute_apres_munmap(void) { volatile char *a = PROJ(4096, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1); munmap((void *)a, 4096); (void)a[0]; }
static void faute_fin_fichier(void)
{
    int f = open("/tmp/court", O_RDWR | O_CREAT, 0600); write(f, "x", 1);
    volatile char *a = PROJ(8192, PROT_READ, MAP_SHARED, f); (void)a[0]; (void)a[4096];
}
static void m_protections(void)
{
    void (*f[])(void) = { faute_lecture_seule, faute_sans_droit, faute_apres_munmap, faute_fin_fichier };
    int attendu[] = { SIGSEGV, SIGSEGV, SIGSEGV, SIGBUS };
    for (int i = 0; i < 4; i++) { int st = fils(f[i]); VRAI(WIFSIGNALED(st) && WTERMSIG(st) == attendu[i]); }
    unlink("/tmp/court");
}
static void m_objet_partage(void)
{
    shm_unlink("/essai");
    int f = shm_open("/essai", O_RDWR | O_CREAT | O_EXCL, 0600); VRAI(f >= 0);
    ERREUR(shm_open("/essai", O_RDWR | O_CREAT | O_EXCL, 0600), EEXIST);
    VRAI(!ftruncate(f, 4096));
    char *a = PROJ(4096, PROT_READ | PROT_WRITE, MAP_SHARED, f); VRAI(a != MAP_FAILED);
    pid_t p = fork();
    if (!p) { int g = shm_open("/essai", O_RDWR, 0); char *b = PROJ(4096, PROT_READ | PROT_WRITE, MAP_SHARED, g); strcpy(b, "du fils"); _exit(0); }
    waitpid(p, 0, 0);
    char t[16] = ""; VRAI(read(f, t, 8) == 8);
    VRAI(!strcmp(a, "du fils") && !strcmp(t, "du fils"));
    char *c = PROJ(4096, PROT_READ | PROT_WRITE, MAP_PRIVATE, f); c[0] = 'D'; VRAI(a[0] == 'd');
    VRAI(!shm_unlink("/essai")); ERREUR(shm_open("/essai", O_RDONLY, 0), ENOENT);
}
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static volatile long total; static int tour;
static void *ajoute_mille(void *a)
{
    for (int i = 0; i < 20000; i++) { pthread_mutex_lock(&mx); long v = total; if (i % 5000 == 0) sched_yield(); total = v + 1; pthread_mutex_unlock(&mx); }
    errno = (int)(long)a; sched_yield();
    return (void *)(long)(errno == (int)(long)a ? (long)a : -1);
}
static void f_creation(void)
{
    pthread_t t[4]; total = 0;
    for (long i = 0; i < 4; i++) VRAI(!pthread_create(&t[i], 0, ajoute_mille, (void *)(i + 1)));
    for (long i = 0; i < 4; i++) { void *r; VRAI(!pthread_join(t[i], &r) && r == (void *)(i + 1)); }
    VRAI(total == 80000);
    VRAI(pthread_join(t[0], 0) == ESRCH);
}
static void *attend_tour(void *a)
{
    pthread_mutex_lock(&mx);
    while (tour != (int)(long)a) pthread_cond_wait(&cond, &mx);
    tour++; pthread_cond_broadcast(&cond);
    pthread_mutex_unlock(&mx);
    return 0;
}
static void f_conditions(void)
{
    pthread_t t[5]; tour = 0;
    for (long i = 4; i >= 0; i--) VRAI(!pthread_create(&t[i], 0, attend_tour, (void *)i));
    for (int i = 0; i < 5; i++) VRAI(!pthread_join(t[i], 0));
    VRAI(tour == 5);
    struct timespec e; clock_gettime(CLOCK_REALTIME, &e); e.tv_nsec += 30000000; if (e.tv_nsec >= 1000000000) e.tv_sec++, e.tv_nsec -= 1000000000;
    pthread_mutex_lock(&mx);
    VRAI(pthread_cond_timedwait(&cond, &mx, &e) == ETIMEDOUT);
    pthread_mutex_unlock(&mx);
}
static pthread_key_t cle; static volatile int detruits, nettoyes, inits; static pthread_once_t une = PTHREAD_ONCE_INIT;
static void detruit(void *v) { detruits += (int)(long)v; }
static void nettoie(void *v) { nettoyes++; }
static void initialise(void) { inits++; }
static void *donnees(void *a)
{
    pthread_once(&une, initialise);
    pthread_setspecific(cle, a); sched_yield();
    return pthread_getspecific(cle);
}
static void *a_annuler(void *a)
{
    pthread_cleanup_push(nettoie, 0);
    for (;;) sleep(10);
    pthread_cleanup_pop(0);
    return 0;
}
static void f_donnees_annulation(void)
{
    pthread_t a, b; void *r, *s;
    VRAI(!pthread_key_create(&cle, detruit));
    pthread_create(&a, 0, donnees, (void *)3); pthread_create(&b, 0, donnees, (void *)4);
    pthread_join(a, &r); pthread_join(b, &s);
    VRAI(r == (void *)3 && s == (void *)4 && detruits == 7 && inits == 1);
    VRAI(!pthread_create(&a, 0, a_annuler, 0)); usleep(30000);
    VRAI(!pthread_cancel(a)); VRAI(!pthread_join(a, &r)); VRAI(r == PTHREAD_CANCELED && nettoyes == 1);
}
static volatile pthread_t porteur;
static void note_fil(int s) { porteur = pthread_self(); }
static void *attend_signal(void *a) { while (!porteur) usleep(10000); return 0; }
static void *sort_tout(void *a) { exit(7); }
static void fin_depuis_un_fil(void) { pthread_t t; pthread_create(&t, 0, sort_tout, 0); for (;;) pause(); }
static void fil_puis_fork(void) { pid_t p = fork(); if (!p) { pthread_t t; void *r; pthread_create(&t, 0, donnees, (void *)1); pthread_join(t, &r); _exit(0); } int st; waitpid(p, &st, 0); _exit(st != 0); }
static void f_signaux_processus(void)
{
    pthread_t t;
    pose(SIGUSR1, note_fil, 0);
    VRAI(!pthread_create(&t, 0, attend_signal, 0));
    VRAI(!pthread_kill(t, SIGUSR1)); VRAI(!pthread_join(t, 0)); VRAI(porteur == t);
    int st = fils(fin_depuis_un_fil); VRAI(WIFEXITED(st) && WEXITSTATUS(st) == 7);
    st = fils(fil_puis_fork); VRAI(st == 0);
}
