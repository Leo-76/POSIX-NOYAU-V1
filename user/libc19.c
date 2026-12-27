/* IPC System V, pseudo-terminaux, identites, waitid, ppoll, fexecve, getentropy */
#include "libc.h"
#include <poll.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>

#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))
static long cinq(long n, long a, long b, long c, long d, long e)
{
    long r;
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}

key_t ftok(const char *chemin, int id)
{
    struct stat s;
    if (stat(chemin, &s)) return -1;
    return (key_t)((unsigned)(id & 0xff) << 24 | (unsigned)(s.st_dev & 0xff) << 16 | (unsigned)(s.st_ino & 0xffff));
}
int msgget(key_t c, int f) { return (int)S2(msgget, c, f); }
int msgctl(int i, int cmd, struct msqid_ds *d) { return (int)S3(msgctl, i, cmd, d); }
int msgsnd(int i, const void *m, size_t n, int f)
{
    __entre_point();
    int r = (int)cinq(SYS_msgsnd, i, (long)m, (long)n, f, 0);
    __sort_point();
    return r;
}
ssize_t msgrcv(int i, void *m, size_t n, long type, int f)
{
    __entre_point();
    ssize_t r = cinq(SYS_msgrcv, i, (long)m, (long)n, type, f);
    __sort_point();
    return r;
}
int semget(key_t c, int n, int f) { return (int)S3(semget, c, n, f); }
int semop(int i, struct sembuf *op, size_t n) { return (int)S3(semop, i, op, n); }
int semctl(int i, int num, int cmd, ...)
{
    long arg = 0;
    if (cmd == SETVAL || cmd == GETALL || cmd == SETALL || cmd == IPC_STAT || cmd == IPC_SET || cmd == IPC_STAT_INDEX) {
        va_list a; va_start(a, cmd);
        arg = cmd == SETVAL ? (long)va_arg(a, int) : va_arg(a, long);       /* les membres de l'union de l'appelant */
        va_end(a);
    }
    return (int)cinq(SYS_semctl, i, num, cmd, arg, 0);
}
int shmget(key_t c, size_t n, int f) { return (int)S3(shmget, c, n, f); }
void *shmat(int i, const void *a, int f) { return (void *)S3(shmat, i, a, f); }
int shmdt(const void *a) { return (int)S1(shmdt, a); }
int shmctl(int i, int cmd, struct shmid_ds *d) { return (int)S3(shmctl, i, cmd, d); }

int posix_openpt(int f) { return open("/dev/ptmx", f); }
static int maitre(int fd, int *n)
{
    if (!S3(ioctl, fd, TIOCGPTN, n)) return 0;
    if (errno == ENOTTY) errno = EINVAL;
    return -1;
}
/* le noyau donne deja l'esclave a l'utilisateur qui ouvre le maitre (mode 620) */
int grantpt(int fd) { int n; return maitre(fd, &n); }
int unlockpt(int fd) { int n = 0; if (maitre(fd, &n)) return -1; n = 0; return (int)S3(ioctl, fd, TIOCSPTLCK, &n); }
int ptsname_r(int fd, char *d, size_t taille)
{
    int n, avant = errno;
    if (S3(ioctl, fd, TIOCGPTN, &n)) { int e = errno; errno = avant; return e; }
    if (taille < sizeof "/dev/pts/0") return ERANGE;
    strcpy(d, "/dev/pts/0"); d[9] = (char)('0' + n);
    return 0;
}
char *ptsname(int fd)
{
    static char nom[16];
    int e = ptsname_r(fd, nom, sizeof nom);
    if (e) { errno = e; return NULL; }
    return nom;
}

int fchown(int f, uid_t u, gid_t g) { return (int)S3(fchown, f, u, g); }
int setreuid(uid_t r, uid_t e) { return (int)S2(setreuid, r, e); }
int setregid(gid_t r, gid_t e) { return (int)S2(setregid, r, e); }
int setresuid(uid_t r, uid_t e, uid_t s) { return (int)S3(setresuid, r, e, s); }
int setresgid(gid_t r, gid_t e, gid_t s) { return (int)S3(setresgid, r, e, s); }
int getresuid(uid_t *r, uid_t *e, uid_t *s) { return (int)S3(getresuid, r, e, s); }
int getresgid(gid_t *r, gid_t *e, gid_t *s) { return (int)S3(getresgid, r, e, s); }
int fexecve(int fd, char *const argv[], char *const envp[])
{
    return (int)cinq(SYS_execveat, fd, (long)"", (long)argv, (long)envp, AT_EMPTY_PATH);
}
int getentropy(void *d, size_t n) { return n > 256 ? (errno = EINVAL, -1) : (int)S2(getrandom, d, n); }

int waitid(idtype_t genre, id_t id, siginfo_t *info, int options)
{
    __entre_point();
    int r = (int)cinq(SYS_waitid, genre, id, (long)info, options, 0);
    __sort_point();
    return r;
}
int ppoll(struct pollfd *f, nfds_t n, const struct timespec *delai, const sigset_t *masque)
{
    __entre_point();
    int r = (int)cinq(SYS_ppoll, (long)f, (long)n, (long)delai, (long)masque, 0);
    __sort_point();
    return r;
}
