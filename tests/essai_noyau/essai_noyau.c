/* essais : identites, fchown, fexecve, getentropy, waitid, ppoll, IPC System V, pseudo-terminaux */
#include "libc.h"
#include <poll.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/time.h>
#include <pthread.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>

static int total, echecs;
#define V(c) do { total++; if (!(c)) { echecs++; printf("ECHEC ligne %d : %s (errno %d)\n", __LINE__, #c, errno); } } while (0)

/* f s'execute dans un fils ; vrai si elle rend 0 */
static int dans_un_fils(int (*f)(void))
{
    int st;
    pid_t p = fork();
    if (!p) _exit(f());
    return p > 0 && waitpid(p, &st, 0) == p && WIFEXITED(st) && !WEXITSTATUS(st);
}
static int ids_reel_effectif(void)
{
    uid_t r, e, s;
    if (setregid(100, 100) || setreuid(1000, 1000)) return 1;
    if (getresuid(&r, &e, &s) || r != 1000 || e != 1000 || s != 1000) return 2;
    if (setreuid(0, -1) != -1 || errno != EPERM) return 3;
    if (setreuid(-1, 0) != -1 || errno != EPERM) return 4;
    if (getresgid(&r, &e, &s) || r != 100 || e != 100 || s != 100) return 5;
    return 0;
}
static int ids_sauvegarde(void)
{
    uid_t r, e, s;
    if (setresuid(1000, 1000, 0)) return 1;                 /* le sauvegarde reste root */
    if (setresuid(-1, 0, -1)) return 2;                     /* et permet d'y revenir */
    if (setresuid(1000, 1001, 1002)) return 3;
    if (getresuid(&r, &e, &s) || r != 1000 || e != 1001 || s != 1002) return 4;
    if (setresuid(-1, 0, -1) != -1 || errno != EPERM) return 5;
    if (setresuid(1002, -1, 1001)) return 6;
    if (setresgid(5, 6, 7) != -1 || errno != EPERM) return 7;
    return 0;
}
static void identites(void)
{
    V(dans_un_fils(ids_reel_effectif));
    V(dans_un_fils(ids_sauvegarde));
    struct stat st;
    int f = open("/tmp/fch", O_CREAT | O_RDWR, 0644);
    V(f >= 0 && !fchown(f, 1000, 100) && !fstat(f, &st) && st.st_uid == 1000 && st.st_gid == 100);
    V(!fchown(f, -1, 0) && !fstat(f, &st) && st.st_uid == 1000 && st.st_gid == 0);
    V(fchown(99, 0, 0) == -1 && errno == EBADF);
    close(f); unlink("/tmp/fch");

    int st2;
    pid_t p = fork();
    if (!p) {
        int e = open("/bin/true", O_RDONLY);
        fcntl(e, F_SETFD, FD_CLOEXEC);
        char *a[] = { "true", NULL }, *env[] = { NULL };
        fexecve(e, a, env);
        _exit(9);
    }
    V(waitpid(p, &st2, 0) == p && WIFEXITED(st2) && !WEXITSTATUS(st2));
    char *a[] = { "x", NULL };
    f = open("/etc/motd", O_RDONLY);
    V(fexecve(f, a, a + 1) == -1 && errno == EACCES);
    close(f);

    unsigned char x[64] = { 0 }, y[64] = { 0 };
    V(getentropy(x, 257) == -1 && errno == EINVAL);
    if (getentropy(x, sizeof x)) { V(errno == EAGAIN); printf("getentropy : pas encore assez d'evenements\n"); }
    else { V(!getentropy(y, sizeof y) && memcmp(x, y, sizeof x)); printf("getentropy : disponible\n"); }
}

static void attente(void)
{
    siginfo_t i;
    V(waitid(P_ALL, 0, &i, WEXITED) == -1 && errno == ECHILD);
    V(waitid(P_ALL, 0, &i, 0) == -1 && errno == EINVAL);
    pid_t p = fork();
    if (!p) { pause(); _exit(0); }
    memset(&i, 1, sizeof i);
    V(!waitid(P_PID, p, &i, WEXITED | WNOHANG) && !i.si_pid && !i.si_signo);
    kill(p, SIGSTOP);
    V(!waitid(P_PID, p, &i, WSTOPPED) && i.si_pid == p && i.si_code == CLD_STOPPED && i.si_status == SIGSTOP);
    kill(p, SIGCONT);
    V(!waitid(P_PID, p, &i, WCONTINUED) && i.si_code == CLD_CONTINUED && i.si_status == SIGCONT);
    kill(p, SIGSTOP); waitid(P_PID, p, &i, WSTOPPED | WNOWAIT);
    int st;
    V(waitpid(p, &st, WUNTRACED) == p && WIFSTOPPED(st));
    kill(p, SIGCONT);
    V(waitpid(p, &st, WCONTINUED) == p && WIFCONTINUED(st));
    kill(p, SIGKILL);
    V(!waitid(P_PGID, 0, &i, WEXITED | WNOWAIT) && i.si_code == CLD_KILLED && i.si_status == SIGKILL && i.si_signo == SIGCHLD);
    V(!waitid(P_ALL, 0, &i, WEXITED) && i.si_pid == p);
    V(waitid(P_PID, p, &i, WEXITED) == -1 && errno == ECHILD);
    p = fork();
    if (!p) _exit(42);
    V(!waitid(P_PID, p, &i, WEXITED) && i.si_code == CLD_EXITED && i.si_status == 42);
}

static volatile int recu;
static void note(int s) { recu = s; }
static void sondage(void)
{
    int t[2];
    pipe(t);
    struct pollfd f = { t[0], POLLIN, 0 };
    struct timespec court = { 0, 20000000 }, long_ = { 5, 0 };
    V(ppoll(&f, 1, &court, NULL) == 0);
    signal(SIGUSR1, note);
    sigset_t bloque, avant, libre;
    sigemptyset(&bloque); sigaddset(&bloque, SIGUSR1); sigprocmask(SIG_BLOCK, &bloque, &avant);
    sigemptyset(&libre);
    raise(SIGUSR1);
    V(!recu && ppoll(&f, 1, &long_, &libre) == -1 && errno == EINTR && recu == SIGUSR1);
    sigset_t apres;
    sigprocmask(SIG_BLOCK, NULL, &apres);
    V(sigismember(&apres, SIGUSR1) == 1);
    sigprocmask(SIG_SETMASK, &avant, NULL);
    write(t[1], "x", 1);
    V(ppoll(&f, 1, NULL, NULL) == 1 && (f.revents & POLLIN));
    close(t[0]); close(t[1]);
}

struct msg { long type; char texte[32]; };
static void messages(void)
{
    key_t c = ftok("/etc/passwd", 'm');
    V(c != -1 && c == ftok("/etc/passwd", 'm') && c != ftok("/etc/passwd", 'n'));
    V(ftok("/absent", 1) == -1 && errno == ENOENT);
    V(msgget(c, 0600) == -1 && errno == ENOENT);
    int q = msgget(c, IPC_CREAT | 0600);
    V(q >= 0 && msgget(c, 0600) == q);
    V(msgget(c, IPC_CREAT | IPC_EXCL | 0600) == -1 && errno == EEXIST);
    struct msg m = { 3, "trois" }, r;
    V(!msgsnd(q, &m, 6, 0));
    m.type = 1; strcpy(m.texte, "un"); V(!msgsnd(q, &m, 3, 0));
    m.type = 2; strcpy(m.texte, "deux"); V(!msgsnd(q, &m, 5, 0));
    struct msqid_ds d;
    V(!msgctl(q, IPC_STAT, &d) && d.msg_qnum == 3 && d.msg_cbytes == 14 && d.msg_lspid == getpid() && d.msg_perm.mode == 0600);
    V(msgrcv(q, &r, 2, 0, IPC_NOWAIT) == -1 && errno == E2BIG);
    V(msgrcv(q, &r, sizeof r.texte, -2, 0) == 3 && r.type == 1);
    V(msgrcv(q, &r, sizeof r.texte, 2, 0) == 5 && !strcmp(r.texte, "deux"));
    V(msgrcv(q, &r, 2, 0, MSG_NOERROR) == 2 && r.type == 3);
    V(msgrcv(q, &r, sizeof r.texte, 0, IPC_NOWAIT) == -1 && errno == ENOMSG);
    m.type = 0; V(msgsnd(q, &m, 1, 0) == -1 && errno == EINVAL);
    /* reception bloquante : le fils envoie ; puis suppression pendant une attente */
    if (!fork()) { usleep(30000); m.type = 7; msgsnd(q, &m, 3, 0); _exit(0); }
    V(msgrcv(q, &r, sizeof r.texte, 7, 0) == 3);
    wait(NULL);
    if (!fork()) { usleep(30000); msgctl(q, IPC_RMID, NULL); _exit(0); }
    V(msgrcv(q, &r, sizeof r.texte, 0, 0) == -1 && errno == EIDRM);
    wait(NULL);
    V(msgsnd(q, &r, 1, 0) == -1 && errno == EINVAL);
}
static int sans_droit(void)
{
    setuid(1000);
    if (msgget(0x1234, 0400) != -1 || errno != EACCES) return 1;
    int q = msgget(0x1234, 0);
    struct msqid_ds d;
    if (q < 0 || msgctl(q, IPC_STAT, &d) != -1 || errno != EACCES) return 2;
    if (msgctl(q, IPC_RMID, NULL) != -1 || errno != EPERM) return 3;
    return 0;
}
static void semaphores(void)
{
    int q = msgget(0x1234, IPC_CREAT | 0600);
    V(dans_un_fils(sans_droit));
    msgctl(q, IPC_RMID, NULL);
    int s = semget(IPC_PRIVATE, 3, 0600);
    V(s >= 0);
    unsigned short v[3] = { 2, 0, 5 }, lu[3];
    V(!semctl(s, 0, SETALL, v) && !semctl(s, 0, GETALL, lu) && lu[0] == 2 && lu[2] == 5);
    V(!semctl(s, 1, SETVAL, 1) && semctl(s, 1, GETVAL) == 1 && semctl(s, 1, GETPID) == getpid());
    struct sembuf tout[2] = { { 0, -1, 0 }, { 1, -2, IPC_NOWAIT } };
    V(semop(s, tout, 2) == -1 && errno == EAGAIN && semctl(s, 0, GETVAL) == 2);      /* tout ou rien */
    struct sembuf prend = { 0, -2, 0 };
    V(!semop(s, &prend, 1) && semctl(s, 0, GETVAL) == 0);
    pid_t p = fork();
    if (!p) _exit(semop(s, &prend, 1) != 0);
    while (semctl(s, 0, GETNCNT) != 1) usleep(10000);
    struct sembuf rend = { 0, 2, 0 };
    V(!semop(s, &rend, 1));
    int st;
    V(waitpid(p, &st, 0) == p && !WEXITSTATUS(st) && semctl(s, 0, GETVAL) == 0);
    p = fork();                                  /* SEM_UNDO : annule a la fin du processus */
    if (!p) { struct sembuf u = { 2, -3, SEM_UNDO }; semop(s, &u, 1); _exit(semctl(s, 2, GETVAL) != 2); }
    V(waitpid(p, &st, 0) == p && !WEXITSTATUS(st) && semctl(s, 2, GETVAL) == 5);
    struct semid_ds d;
    V(!semctl(s, 0, IPC_STAT, &d) && d.sem_nsems == 3 && d.sem_otime);
    struct sembuf zero = { 1, 0, IPC_NOWAIT };
    V(semop(s, &zero, 1) == -1 && errno == EAGAIN);
    V(!semctl(s, 0, IPC_RMID) && semop(s, &rend, 1) == -1 && errno == EINVAL);
}
static void partage(void)
{
    int h = shmget(IPC_PRIVATE, 10000, 0600);
    V(h >= 0);
    char *a = shmat(h, NULL, 0), *b = shmat(h, NULL, SHM_RDONLY);
    V(a != (void *)-1 && b != (void *)-1 && a != b);
    strcpy(a + 8000, "partage");
    V(!strcmp(b + 8000, "partage"));
    struct shmid_ds d;
    V(!shmctl(h, IPC_STAT, &d) && d.shm_nattch == 2 && d.shm_segsz == 10000 && d.shm_cpid == getpid());
    pid_t p = fork();
    if (!p) { a[0] = 'f'; _exit(shmdt(a) != 0); }
    int st;
    V(waitpid(p, &st, 0) == p && !WEXITSTATUS(st) && b[0] == 'f');
    V(!shmdt(b) && !shmctl(h, IPC_STAT, &d) && d.shm_nattch == 1);
    V(shmdt(b) == -1 && errno == EINVAL);
    V(!shmctl(h, IPC_RMID, NULL) && a[0] == 'f');             /* reste lisible jusqu'au detachement */
    V(shmat(h, NULL, 0) == (void *)-1 && errno == EINVAL);
    V(!shmdt(a));
}

/* lit sur le maitre jusqu'a trouver voulu, avec une limite de temps */
static int attend_texte(int m, const char *voulu)
{
    char b[512];
    size_t n = 0;
    struct pollfd f = { m, POLLIN, 0 };
    while (n < sizeof b - 1 && poll(&f, 1, 3000) == 1) {
        ssize_t k = read(m, b + n, sizeof b - 1 - n);
        if (k <= 0) break;
        n += k; b[n] = 0;
        if (strstr(b, voulu)) return 1;
    }
    return 0;
}
static void pseudo_terminaux(void)
{
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    V(m >= 0 && !grantpt(m));
    char *nom = ptsname(m), court[4], copie[32];
    V(nom && !strncmp(nom, "/dev/pts/", 9));
    V(ptsname_r(m, court, sizeof court) == ERANGE && ptsname_r(0, copie, sizeof copie) != 0);
    strcpy(copie, nom ? nom : "");
    V(open(copie, O_RDWR | O_NOCTTY) == -1 && errno == EIO);    /* encore verrouille */
    V(!unlockpt(m));
    int e = open(copie, O_RDWR | O_NOCTTY);
    V(e >= 0 && isatty(e) && !strcmp(ttyname(e), copie));
    char b[64];
    V(write(m, "bonjour\n", 8) == 8 && read(e, b, sizeof b) == 8 && !memcmp(b, "bonjour\n", 8));
    V(attend_texte(m, "bonjour\r\n"));                          /* echo */
    V(write(e, "salut\n", 6) == 6 && attend_texte(m, "salut\r\n"));
    struct termios t;
    V(!tcgetattr(e, &t));
    t.c_lflag &= ~(ICANON | ECHO); t.c_cc[VMIN] = 1;
    V(!tcsetattr(e, TCSANOW, &t) && write(m, "a", 1) == 1 && read(e, b, sizeof b) == 1 && b[0] == 'a');
    struct winsize w = { 40, 100, 0, 0 }, w2;
    V(!tcsetwinsize(m, &w) && !tcgetwinsize(e, &w2) && w2.ws_row == 40 && w2.ws_col == 100);
    /* e reste ouvert : sans aucun esclave ouvert, le maitre lit la fin de fichier */

    /* une session sur le pseudo-terminal : terminal de controle, Ctrl-C, raccrochage */
    int tube[2];
    pipe(tube);
    pid_t p = fork();
    if (!p) {
        setsid();
        int s = open(copie, O_RDWR), c = open("/dev/tty", O_RDWR);
        if (s < 0 || c < 0 || tcgetpgrp(s) != getpid()) _exit(1);
        struct termios u;
        tcgetattr(s, &u); u.c_lflag |= ICANON | ECHO | ISIG; tcsetattr(s, TCSANOW, &u);
        write(c, "pret\n", 5);
        char l[32];
        read(s, l, sizeof l);
        _exit(2);
    }
    V(attend_texte(m, "pret"));
    write(m, "\003", 1);
    int st;
    V(waitpid(p, &st, 0) == p && WIFSIGNALED(st) && WTERMSIG(st) == SIGINT);
    p = fork();
    if (!p) {
        close(m);                       /* sinon le fils garde le maitre ouvert */
        setsid();
        int s = open(copie, O_RDWR);
        write(tube[1], "x", 1);
        char l[32];
        read(s, l, sizeof l);
        _exit(3);
    }
    read(tube[0], b, 1);
    close(m);                                                   /* raccrochage */
    V(waitpid(p, &st, 0) == p && WIFSIGNALED(st) && WTERMSIG(st) == SIGHUP);
    V(open(copie, O_RDWR | O_NOCTTY) == -1 && errno == EIO);
    V(read(e, b, sizeof b) == 0 && write(e, "x", 1) == -1 && errno == EIO);
    close(e);
    /* le dernier esclave ferme : fin de fichier cote maitre ; la place est reutilisee */
    m = posix_openpt(O_RDWR | O_NOCTTY);
    V(m >= 0 && !unlockpt(m) && !strcmp(ptsname(m), copie));
    e = open(copie, O_RDWR | O_NOCTTY);
    write(e, "fin", 3); close(e);
    V(read(m, b, sizeof b) == 3 && read(m, b, sizeof b) == 0);
    close(m);
    close(tube[0]); close(tube[1]);
}

/* -c : laisse un objet de chaque genre, de cle 0x4242, pour essayer ipcs et ipcrm */
static int cree(void)
{
    struct msg m = { 1, "abc" };
    int q = msgget(0x4242, IPC_CREAT | 0640), h = shmget(0x4242, 5000, IPC_CREAT | 0600);
    return q < 0 || msgsnd(q, &m, 3, 0) || h < 0 || shmat(h, NULL, 0) == (void *)-1 || semget(0x4242, 2, IPC_CREAT | 0644) < 0;
}
static volatile int reveils, virtuels;
static void sonne(int s) { if (s == SIGALRM) reveils++; else virtuels++; }
static void minuteries(void)
{
    struct itimerval v = { { 0, 20000 }, { 0, 20000 } }, lu, zero = { { 0, 0 }, { 0, 0 } };
    signal(SIGALRM, sonne); signal(SIGVTALRM, sonne);
    V(!setitimer(ITIMER_REAL, &v, NULL));
    V(!getitimer(ITIMER_REAL, &lu) && lu.it_interval.tv_usec == 20000 && lu.it_value.tv_usec <= 20000);
    while (reveils < 3) pause();
    V(!setitimer(ITIMER_REAL, &zero, &lu) && lu.it_interval.tv_usec == 20000);
    V(!setitimer(ITIMER_VIRTUAL, &v, NULL));
    for (volatile long k = 0; virtuels < 2 && k < 2000000000L; k++) ;
    V(virtuels >= 2);
    V(!setitimer(ITIMER_VIRTUAL, &zero, NULL));
    V(setitimer(7, &v, NULL) == -1 && errno == EINVAL);
    signal(SIGALRM, SIG_DFL); signal(SIGVTALRM, SIG_DFL);
}
static sigset_t vu_par_le_fil;
static void *regarde(void *a) { pthread_sigmask(SIG_SETMASK, NULL, &vu_par_le_fil); return a; }
static void masque_des_fils(void)
{
    sigset_t m, avant;
    pthread_t f;
    sigemptyset(&m); sigaddset(&m, SIGUSR1); sigaddset(&m, SIGUSR2);
    V(!pthread_sigmask(SIG_SETMASK, &m, &avant));
    V(!pthread_create(&f, NULL, regarde, NULL) && !pthread_join(f, NULL));
    V(sigismember(&vu_par_le_fil, SIGUSR1) == 1 && sigismember(&vu_par_le_fil, SIGUSR2) == 1);
    pthread_sigmask(SIG_SETMASK, &avant, NULL);
}
/* un fichier de 5 Mo : au-dela d'un seul niveau d'index */
static void grand_fichier(void)
{
    static char bloc[4096], lu[4096];
    int f = open("/tmp/grand", O_RDWR | O_CREAT | O_TRUNC, 0600), k;
    V(f >= 0);
    for (k = 0; k < 1280; k++) { memset(bloc, k & 127, sizeof bloc); if (write(f, bloc, sizeof bloc) != sizeof bloc) break; }
    V(k == 1280);
    V(lseek(f, 1100 * 4096L, SEEK_SET) >= 0 && read(f, lu, sizeof lu) == sizeof lu && lu[0] == (1100 & 127));
    V(!ftruncate(f, 4096) && !ftruncate(f, 3 << 20) && lseek(f, 2 << 20, SEEK_SET) >= 0 && read(f, lu, 1) == 1 && !lu[0]);
    close(f); unlink("/tmp/grand");
}
int main(int argc, char **argv)
{
    if (argc > 1) return !strcmp(argv[1], "-c") ? cree() : 2;
    identites();
    attente();
    sondage();
    messages();
    semaphores();
    partage();
    pseudo_terminaux();
    minuteries();
    masque_des_fils();
    grand_fichier();
    printf("essai_noyau : %d/%d\n", total - echecs, total);
    return echecs != 0;
}
