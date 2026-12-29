static void arrete(int s)
{
    cur->etat = ARRETE; moi->etat = F_PRET; cur->sig_arret = s; cur->arret_signale = 0; cur->continue_signale = 0;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == cur->ppid) {
        if (!(procs[i].act[SIGCHLD].sa_flags & SA_NOCLDSTOP)) signal_fils(&procs[i], cur, CLD_STOPPED, s);
        reveiller(&procs[i]);
    }
    sched();                     /* reprend apres SIGCONT ou SIGKILL */
}
/* appel >= 0 : numero de l'appel systeme en cours, a relancer ou a faire echouer avec EINTR */
void signaux_livre(struct cadre *c, int appel)
{
    int relance = appel >= 0 && ((long)c->rax == -ERESTART || (long)c->rax == -ERESTART_NOHAND);
    int sans = relance && (long)c->rax == -ERESTART_NOHAND;
    while (signal_en_attente(moi)) {
        int s = __builtin_ctzl((moi->pending | cur->pending) & ~moi->bloques) + 1;
        siginfo_t info;
        signal_prend(moi, s, &info);
        struct sigaction a = cur->act[s];
        if (cur->ktr) ktrace_signal(s, info.si_code, (u64)a.sa_handler);
        if (s == SIGKILL) proc_exit(s);
        if (cur->suivi) {                   /* le pere decide : il voit un arret, puis choisit le signal */
            moi->tf = c;
            arrete(s);
            s = cur->suivi_sig; cur->suivi_sig = 0;
            if (!s) continue;
            a = cur->act[s];
            memset(&info, 0, sizeof info); info.si_signo = s;
            if (s == SIGKILL) proc_exit(s);
        }
        if (s == SIGSTOP) { if (!cur->suivi) arrete(s); continue; }
        if (a.sa_handler == SIG_IGN) continue;
        if (a.sa_handler == SIG_DFL) {
            if (ignore_par_defaut(s)) continue;
            if (BIT(s) & SIG_ARRET) { arrete(s); continue; }
            proc_exit(s);
        }
        if (relance) {
            if (!sans && (a.sa_flags & SA_RESTART)) { c->rax = appel; c->rip -= 2; }
            else c->rax = -EINTR;
            relance = 0;
            moi->sommeil = 0;
        }
        /* une adresse hors zone ferait fauter iretq dans le noyau */
        if ((u64)a.sa_handler >= USER_TOP) proc_exit(SIGSEGV);
        struct cadre_signal f;
        f.retour = (u64)a.sa_restorer;
        f.cadre = *c;
        f.masque = moi->a_masque_sauve ? moi->masque_sauve : moi->bloques;
        moi->a_masque_sauve = 0;
        f.info = info;
        fpu_garde(fpu_tampon); memcpy(f.fpu, fpu_tampon, 512);
        u64 haut = c->rsp - 128, base = (u64)moi->pile_sig.ss_sp;
        if ((a.sa_flags & SA_ONSTACK) && !(moi->pile_sig.ss_flags & SS_DISABLE) && moi->pile_sig.ss_size
            && !(c->rsp > base && c->rsp <= base + moi->pile_sig.ss_size)) haut = base + moi->pile_sig.ss_size;
        u64 sp = ((haut - sizeof f) & ~15UL) - 8;
        if (copyout(sp, &f, sizeof f)) proc_exit(SIGSEGV);
        moi->bloques |= (a.sa_mask | ((a.sa_flags & SA_NODEFER) ? 0 : BIT(s))) & ~NON_MASQUABLES;
        if (a.sa_flags & SA_RESETHAND) cur->act[s].sa_handler = SIG_DFL;
        fpu_rend(fpu_neuf);              /* le gestionnaire part d'un etat propre */
        c->rsp = sp; c->rip = (u64)a.sa_handler; c->rdi = s;
        c->rsi = sp + __builtin_offsetof(struct cadre_signal, info); c->rdx = sp + __builtin_offsetof(struct cadre_signal, masque);
        return;
    }
    if (relance) { c->rax = appel; c->rip -= 2; }        /* aucun gestionnaire : on recommence */
    if (moi->a_masque_sauve) { moi->bloques = moi->masque_sauve; moi->a_masque_sauve = 0; }
}
