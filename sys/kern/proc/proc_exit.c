static void previent_orphelins(int pgid)
{
    int arrete = 0;
    for (int i = 0; i < NPROC; i++) arrete |= procs[i].etat == ARRETE && procs[i].pgid == pgid;
    if (arrete && groupe_orphelin(pgid, cur)) { signal_groupe(pgid, SIGHUP); signal_groupe(pgid, SIGCONT); }
}

static void libere(struct proc *p) { p->etat = LIBRE; p->pid = p->pgid = p->sid = 0; }

void proc_exit(int statut)
{
    if (cur->pid == 1) { kprintf("[noyau] init s'est termine (statut %d)\n", statut); panique("init mort"); }
    autres_fils_tues();
    compta_note(statut);
    prof_fin();
    robuste_libere(moi);
    ipc_fin(cur->pid);
    ipc_port_fin(cur->pid);
    semaphore_fin(cur->pid);
    pc_releve_fin(cur->pid);
    if (moi->tenu) { struct file *t = moi->tenu; moi->tenu = NULL; file_ferme(t); }
    for (int i = 0; i < OPEN_MAX; i++) if (cur->fd[i]) { file_ferme(cur->fd[i]); cur->fd[i] = NULL; }
    shm_detache_tout(cur);
    regions_libere(cur);
    iput(cur->cwd); cur->cwd = NULL;
    if (cur->prac) iput(cur->prac), cur->prac = NULL;
    trace_arrete(cur);
    ktrace_arrete(cur);
    if (cur->sid == cur->pid) tty_fin_session(cur->sid);
    vm_noyau(); vm_detruit(cur->pml4); cur->pml4 = NULL;
    struct proc *pere = NULL, *adopte = faucheur_de(cur);
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == cur->ppid) pere = &procs[i];
    /* les orphelins sont adoptes par le faucheur le plus proche (procctl), init a defaut */
    int oubli = adopte->pid != 1 && (adopte->act[SIGCHLD].sa_handler == SIG_IGN || (adopte->act[SIGCHLD].sa_flags & SA_NOCLDWAIT));
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].ppid == cur->pid) {
        procs[i].ppid = adopte->pid;
        if (procs[i].pdeathsig && procs[i].etat != ZOMBIE) signal_envoie(&procs[i], procs[i].pdeathsig);
        if (procs[i].suivi) procs[i].suivi = 0, signal_envoie(&procs[i], SIGKILL);
        if (procs[i].etat == ZOMBIE) {
            signal_envoie(adopte, SIGCHLD); reveiller(adopte);
            if (oubli) { libere(&procs[i]); continue; }
        } else if (procs[i].sig_pere) signal_envoie(&procs[i], procs[i].sig_pere);
        if (procs[i].pgid != cur->pgid) previent_orphelins(procs[i].pgid);
    }
    previent_orphelins(cur->pgid);
    cur->statut = statut; cur->etat = ZOMBIE;
    if (pere) {
        int oublie = pere->act[SIGCHLD].sa_handler == SIG_IGN || (pere->act[SIGCHLD].sa_flags & SA_NOCLDWAIT);
        if (statut & 0x7f) signal_fils(pere, cur, CLD_KILLED, statut & 0x7f);
        else signal_fils(pere, cur, CLD_EXITED, statut >> 8);
        reveiller(pere);
        if (oublie) libere(cur);        /* pas de zombie si le pere ignore SIGCHLD */
    }
    moi->etat = F_LIBRE;               /* sa pile noyau sert encore jusqu'au changement de contexte */
    sched();
    panique("un zombie s'est reveille");
}
