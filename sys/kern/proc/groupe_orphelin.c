/* groupe orphelin : aucun membre n'a de pere dans la meme session mais hors du groupe */
int groupe_orphelin(int pgid, struct proc *mourant)
{
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || p->etat == ZOMBIE || p == mourant || p->pgid != pgid) continue;
        for (int j = 0; j < NPROC; j++) {
            struct proc *q = &procs[j];
            if (q->etat != LIBRE && q->etat != ZOMBIE && q != mourant && q->pid == p->ppid && q->pid != 1
                && q->sid == p->sid && q->pgid != pgid) return 0;
        }
    }
    return 1;
}
