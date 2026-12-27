/* retire un exemplaire du signal s en attente pour le fil t et rend son information */
int signal_prend(struct fil *t, int s, siginfo_t *i)
{
    struct proc *p = t->p;
    memset(i, 0, sizeof *i); i->si_signo = s;
    if (t->pending & BIT(s)) {                  /* signal adresse a ce fil */
        t->pending &= ~BIT(s); i->si_code = SI_TKILL; i->si_pid = p->pid; i->si_uid = p->uid;
        return s;
    }
    if (s < SIGRTMIN) { *i = p->info[s]; i->si_signo = s; p->pending &= ~BIT(s); return s; }
    int pris = -1, restent = 0;
    for (int k = 0; k < p->nfile; k++) if (p->file[k].si_signo == s) { if (pris < 0) pris = k; else restent = 1; }
    if (pris >= 0) {
        *i = p->file[pris];
        for (int k = pris; k + 1 < p->nfile; k++) p->file[k] = p->file[k + 1];
        p->nfile--;
    }
    if (!restent) p->pending &= ~BIT(s);
    return s;
}
