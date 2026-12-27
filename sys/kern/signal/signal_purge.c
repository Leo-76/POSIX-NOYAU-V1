#define NON_MASQUABLES (BIT(SIGKILL) | BIT(SIGSTOP))
#define SIG_ARRET (BIT(SIGSTOP) | BIT(SIGTSTP) | BIT(SIGTTIN) | BIT(SIGTTOU))

static int ignore_par_defaut(int s) { return s == SIGCHLD || s == SIGCONT || s == SIGURG || s == SIGWINCH; }
static int ignore(struct proc *p, int s)
{
    sighandler_t h = p->act[s].sa_handler;
    return h == SIG_IGN || (h == SIG_DFL && ignore_par_defaut(s));
}
void signal_purge(struct proc *p, int s)
{
    int j = 0;
    for (int i = 0; i < p->nfile; i++) if (p->file[i].si_signo != s) p->file[j++] = p->file[i];
    p->nfile = j; p->pending &= ~BIT(s);
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) fils[i].pending &= ~BIT(s);
}
