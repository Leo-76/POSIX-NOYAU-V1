/* un fil neuf du processus p ; il reste endormi tant que l'appelant ne le declare pas pret */
struct fil *fil_alloue(struct proc *p)
{
    for (int i = 0; i < NFIL; i++) if (fils[i].etat == F_LIBRE) {
        struct fil *f = &fils[i]; u8 *pile = f->kpile;
        memset(f, 0, sizeof *f);
        f->kpile = pile; f->p = p; f->etat = F_DORT;
        memcpy(f->fpu, fpu_neuf, sizeof f->fpu);
        /* pile noyau initiale : swtch "revient" dans retour_trap avec le cadre utilisateur */
        f->tf = (struct cadre *)(pile + KPILE) - 1;
        u64 *s = (u64 *)f->tf;
        *--s = (u64)retour_trap;
        for (int j = 0; j < 6; j++) *--s = 0;
        f->ksp = (u64)s;
        return f;
    }
    return NULL;
}
