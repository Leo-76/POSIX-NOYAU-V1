/* cherche (et attend) un fils dont l'etat change : genre P_ALL, P_PID ou P_PGID.
   Rend 1 avec le fils et le genre de changement (CLD_*), 0 pour WNOHANG, ou une erreur. */
static long attend(int genre, int id, int options, struct proc **res, int *quoi)
{
    int interrompu = 0;
    for (;;) {
        int enfants = 0;
        for (int i = 0; i < NPROC; i++) {
            struct proc *p = &procs[i];
            if (p->etat == LIBRE || p->ppid != cur->pid) continue;
            if (genre == P_PID && p->pid != id) continue;
            if (genre == P_PGID && p->pgid != id) continue;
            enfants++;
            if (p->etat == ZOMBIE) {
                if (!(options & WEXITED)) continue;
                *quoi = p->statut & 0x7f ? CLD_KILLED : CLD_EXITED;
            } else if (p->etat == ARRETE && (options & WSTOPPED) && !p->arret_signale) *quoi = CLD_STOPPED;
            else if (p->continue_signale && (options & WCONTINUED)) *quoi = CLD_CONTINUED;
            else continue;
            *res = p;
            return 1;
        }
        if (!enfants) return -ECHILD;
        if (options & WNOHANG) return 0;
        /* un fils devenu pret pendant le meme reveil passe avant l'interruption */
        if (interrompu) return -ERESTART;
        interrompu = dormir(cur);
    }
}
