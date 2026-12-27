void sys_sigreturn(struct cadre *c)
{
    struct cadre_signal f;
    /* le retour du gestionnaire a depile l'adresse de retour */
    if (copyin(&f, c->rsp - 8, sizeof f)) proc_exit(SIGSEGV);
    moi->bloques = f.masque & ~NON_MASQUABLES;
    memcpy(fpu_tampon, f.fpu, 512);
    /* un bit reserve de MXCSR ferait fauter fxrstor dans le noyau */
    u32 permis = *(u32 *)(fpu_neuf + 28);
    *(u32 *)(fpu_tampon + 24) &= permis ? permis : 0xFFBF;
    fpu_rend(fpu_tampon);
    u64 cs = c->cs, ss = c->ss;
    *c = f.cadre;
    c->cs = cs; c->ss = ss; c->rflags = (c->rflags & 0xCD5) | 0x202;   /* aucune elevation de privilege */
    if (c->rip >= USER_TOP) proc_exit(SIGSEGV);
}
