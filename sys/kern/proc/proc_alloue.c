/* valeurs de depart des limites ; les rangs sont ceux de <sys/resource.h> */
void limites_initiales(struct proc *p)
{
    for (int i = 0; i < 7; i++) p->lim[i].cur = p->lim[i].max = ~0UL;
    p->lim[0].cur = 0;                                          /* CORE : aucun fichier core */
    p->lim[4].cur = p->lim[4].max = OPEN_MAX;                   /* NOFILE */
    p->lim[5].cur = p->lim[5].max = USER_PILE_PAGES * PAGE;     /* STACK */
}
/* octets d'adresses occupes : image et tas, pile, projections */
u64 vm_taille(struct proc *p)
{
    if (!p->brk_debut) return 0;
    u64 n = p->brk - 0x40000000UL + p->lim[5].cur;
    for (int i = 0; i < NREGION; i++) if (p->regions[i].fin) n += p->regions[i].fin - p->regions[i].debut;
    return n;
}
struct proc *proc_alloue(void)
{
    for (int i = 0; i < NPROC; i++) if (procs[i].etat == LIBRE) {
        struct proc *p = &procs[i];
        memset(p, 0, sizeof *p);
        p->pid = pid_nouveau();
        p->lim_fichier = p->lim_fichier_max = TAILLE_MAX;
        limites_initiales(p);
        p->etat = VIVANT;
        return p;
    }
    return NULL;
}
