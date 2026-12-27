static int executable(struct fil *f) { return f->etat == F_PRET && f->p->etat == VIVANT; }
/* nice > 0 : le fil laisse passer des tours ; nice < 0 : il garde le processeur plus de tics. 0 : rien ne change. */
static int saute_tour(struct fil *f)
{
    if (f->p->nice <= 0 || f->passe >= (f->p->nice + 3) / 4) return 0;
    f->passe++;
    return 1;
}
void ordonnanceur(void)
{
    static int dernier;
    for (;;) {
        int trouve = 0;
        int haute = -1;
        for (int i = 0; i < NFIL; i++) if (executable(&fils[i]) && fils[i].prio > haute) haute = fils[i].prio;
        for (int k = 1; k <= NFIL; k++) {
            int i = (dernier + k) % NFIL;
            if (!executable(&fils[i]) || fils[i].prio < haute) continue;
            if (saute_tour(&fils[i])) { trouve = 2; continue; }
            fils[i].passe = 0;
            dernier = i; moi = &fils[i]; cur = moi->p; trouve = 1;
            vm_active(cur->pml4);
            msr_fs(moi->fsbase);
            tss_pile((u64)(moi->kpile + KPILE));
            fpu_rend(moi->fpu);           /* le noyau n'emploie pas ces registres : ils restent au fil */
            swtch(&ctx_ordo, moi->ksp);
            fpu_garde(moi->fpu);
            vm_noyau(); cur = NULL; moi = NULL;
            break;
        }
        if (!trouve) __asm__ volatile("sti; hlt; cli");
    }
}
