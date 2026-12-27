struct proc *proc_alloue(void)
{
    for (int i = 0; i < NPROC; i++) if (procs[i].etat == LIBRE) {
        struct proc *p = &procs[i];
        memset(p, 0, sizeof *p);
        p->pid = pid_nouveau();
        p->lim_fichier = p->lim_fichier_max = TAILLE_MAX;
        p->etat = VIVANT;
        return p;
    }
    return NULL;
}
