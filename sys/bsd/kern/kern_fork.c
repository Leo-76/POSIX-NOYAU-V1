/* rfork, a la maniere de BSD : un fork dont on choisit ce que le fils recoit.
   La table des descripteurs ne se partage pas (RFFDG ou RFCFDG sont exiges avec
   RFPROC) et la memoire non plus (pas de RFMEM). */
#include "k.h"
#include "sys/unistd.h"

long sys_rfork(int drapeaux)
{
    if (drapeaux & ~(RFPROC | RFFDG | RFCFDG | RFNOWAIT)) return -EINVAL;
    if ((drapeaux & RFFDG) && (drapeaux & RFCFDG)) return -EINVAL;
    if (!(drapeaux & RFPROC)) {
        /* sur le processus courant : seule la table des descripteurs se vide */
        if (drapeaux & RFNOWAIT) return -EINVAL;
        if (drapeaux & RFCFDG) for (int i = 0; i < OPEN_MAX; i++) if (cur->fd[i]) sys_close(i);
        return 0;
    }
    if (!(drapeaux & (RFFDG | RFCFDG))) return -EINVAL;
    int pid = sys_fork();
    if (pid < 0) return pid;
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) p = &procs[i];
    if (!p) return pid;
    if (drapeaux & RFCFDG) {
        /* les references viennent d'etre prises par fork : le pere garde les siennes */
        for (int i = 0; i < OPEN_MAX; i++) if (p->fd[i]) p->fd[i]->refs--, p->fd[i] = NULL;
        p->cloexec = 0;
    }
    /* detache : adopte tout de suite, le pere n'a ni SIGCHLD ni wait a faire */
    if (drapeaux & RFNOWAIT) p->ppid = faucheur_de(cur)->pid;
    return pid;
}
