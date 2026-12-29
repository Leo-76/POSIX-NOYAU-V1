/* appele a chaque tic pour chaque processus */
void temps_tic(struct proc *p)
{
    for (int i = 0; i < TIMER_MAX; i++) {
        struct minuteur *m = &p->minuteurs[i];
        if (!m->pris || !m->fin || tics < m->fin) continue;
        m->fin = m->periode ? m->fin + m->periode : 0;
        if (m->notifie != SIGEV_SIGNAL) continue;
        int deja = 0;
        if (m->signo >= SIGRTMIN) { for (int k = 0; k < p->nfile; k++) deja |= p->file[k].si_signo == m->signo && p->file[k].si_code == SI_TIMER; }
        else deja = (p->pending & BIT(m->signo)) != 0;
        if (deja) { m->perdus++; continue; }
        siginfo_t s; memset(&s, 0, sizeof s);
        s.si_signo = m->signo; s.si_code = SI_TIMER; s.si_value = m->valeur;
        signal_info(p, m->signo, &s);
    }
}
