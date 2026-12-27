/* ipcs : etat des files de messages, segments partages et ensembles de semaphores */
#include "libc.h"
#include <grp.h>
#include <pwd.h>
#include <time.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>

static int ob, oc, oo, op, ot;

static void usager(uid_t u) { struct passwd *p = getpwuid(u); if (p) printf(" %-8s", p->pw_name); else printf(" %-8u", u); }
static void groupe(gid_t g) { struct group *p = getgrgid(g); if (p) printf(" %-8s", p->gr_name); else printf(" %-8u", g); }
static void heure(time_t t, int jamais)
{
    struct tm *m = jamais ? NULL : localtime(&t);
    if (m) printf(" %2d:%02d:%02d", m->tm_hour, m->tm_min, m->tm_sec);
    else printf(" no-entry");
}
/* colonnes communes : type, identifiant, cle, mode, proprietaire et createur */
static void debut(char type, int id, const struct ipc_perm *p, char ecriture)
{
    char m[12] = "-----------";
    if (p->mode & IPC_ATTEND_ENVOI) m[0] = 'S';
    if (p->mode & IPC_ATTEND_RECEPTION) m[1] = 'R';
    for (int k = 0; k < 3; k++) {
        if (p->mode >> (6 - 3 * k) & 4) m[2 + 3 * k] = 'r';
        if (p->mode >> (6 - 3 * k) & 2) m[3 + 3 * k] = ecriture;
    }
    printf("%c %6d 0x%08x %s ", type, id, (unsigned)p->__key, m);
    usager(p->uid); groupe(p->gid);
    if (oc) usager(p->cuid), groupe(p->cgid);
}
static void entete(int genre)
{
    printf("T     ID KEY        MODE         OWNER    GROUP   ");
    if (oc) printf(" CREATOR  CGROUP  ");
    if (genre == 0) {
        if (oo) printf(" CBYTES QNUM");
        if (ob) printf(" QBYTES");
        if (op) printf(" LSPID LRPID");
        if (ot) printf(" STIME    RTIME   ");
    } else if (genre == 1) {
        if (oo) printf(" NATTCH");
        if (ob) printf(" SEGSZ");
        if (op) printf(" CPID  LPID");
        if (ot) printf(" ATIME    DTIME   ");
    } else {
        if (ob) printf(" NSEMS");
        if (ot) printf(" OTIME   ");
    }
    if (ot) printf(" CTIME");
    printf("\n");
}
int main(int argc, char **argv)
{
    int q = 0, m = 0, s = 0, c;
    while ((c = getopt(argc, argv, "qmsabcopt")) != -1) {
        if (c == 'q') q = 1;
        else if (c == 'm') m = 1;
        else if (c == 's') s = 1;
        else if (c == 'a') ob = oc = oo = op = ot = 1;
        else if (c == 'b') ob = 1;
        else if (c == 'c') oc = 1;
        else if (c == 'o') oo = 1;
        else if (c == 'p') op = 1;
        else if (c == 't') ot = 1;
        else break;
    }
    if (c != -1 || optind < argc) { fputs("usage: ipcs [-qms] [-a|-bcopt]\n", stderr); return 2; }
    if (!q && !m && !s) q = m = s = 1;
    time_t t = time(NULL);
    char date[64];
    strftime(date, sizeof date, "%a %b %e %H:%M:%S %Z %Y", localtime(&t));
    printf("IPC status from <noyau> as of %s\n", date);
    if (q) {
        entete(0); printf("Message Queues:\n");
        for (int i = 0; i < 32; i++) {
            struct msqid_ds d;
            int id = msgctl(i, IPC_STAT_INDEX, &d);
            if (id < 0) continue;
            debut('q', id, &d.msg_perm, 'w');
            if (oo) printf(" %6lu %4lu", d.msg_cbytes, d.msg_qnum);
            if (ob) printf(" %6lu", d.msg_qbytes);
            if (op) printf(" %5d %5d", d.msg_lspid, d.msg_lrpid);
            if (ot) heure(d.msg_stime, !d.msg_lspid), heure(d.msg_rtime, !d.msg_lrpid), heure(d.msg_ctime, 0);
            printf("\n");
        }
    }
    if (m) {
        entete(1); printf("Shared Memory:\n");
        for (int i = 0; i < 32; i++) {
            struct shmid_ds d;
            int id = shmctl(i, IPC_STAT_INDEX, &d);
            if (id < 0) continue;
            debut('m', id, &d.shm_perm, 'w');
            if (oo) printf(" %6lu", d.shm_nattch);
            if (ob) printf(" %5lu", d.shm_segsz);
            if (op) printf(" %4d %5d", d.shm_cpid, d.shm_lpid);
            if (ot) heure(d.shm_atime, !d.shm_atime), heure(d.shm_dtime, !d.shm_dtime), heure(d.shm_ctime, 0);
            printf("\n");
        }
    }
    if (s) {
        entete(2); printf("Semaphores:\n");
        for (int i = 0; i < 32; i++) {
            struct semid_ds d;
            int id = semctl(i, 0, IPC_STAT_INDEX, &d);
            if (id < 0) continue;
            debut('s', id, &d.sem_perm, 'a');
            if (ob) printf(" %5lu", d.sem_nsems);
            if (ot) heure(d.sem_otime, !d.sem_otime), heure(d.sem_ctime, 0);
            printf("\n");
        }
    }
    return 0;
}
