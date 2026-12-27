static int du_processus(struct fil *f, struct proc *p) { return f->etat != F_LIBRE && f->p == p; }
static int veut(struct fil *f, int s) { return !(f->bloques & BIT(s)) || (f->attendu & BIT(s)); }
static void interrompt(struct fil *f) { if (f->etat == F_DORT) f->interrompu = 1, f->etat = F_PRET, f->canal = NULL; }
/* effets immediats d'un envoi ; renvoie 0 s'il faut jeter le signal */
static int recevable(struct proc *p, int s)
{
    int bloque = 0;
    for (int i = 0; i < NFIL; i++) if (du_processus(&fils[i], p)) {
        if (s == SIGCONT) fils[i].pending &= ~SIG_ARRET;
        if (BIT(s) & SIG_ARRET) fils[i].pending &= ~BIT(SIGCONT);
        if (fils[i].bloques & BIT(s)) bloque = 1;
    }
    if (s == SIGCONT) {
        p->pending &= ~SIG_ARRET;
        if (p->etat == ARRETE) {                /* la reprise se voit par waitid et waitpid(WCONTINUED) */
            p->etat = VIVANT; p->continue_signale = 1;
            for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == p->ppid) {
                if (!(procs[i].act[SIGCHLD].sa_flags & SA_NOCLDSTOP)) signal_fils(&procs[i], p, CLD_CONTINUED, SIGCONT);
                reveiller(&procs[i]);
            }
        }
    }
    if (BIT(s) & SIG_ARRET) p->pending &= ~BIT(SIGCONT);
    if (s == SIGKILL && p->etat == ARRETE) p->etat = VIVANT;
    if (p->pid == 1 && p->act[s].sa_handler == SIG_DFL) return 0;   /* init est protege */
    return !ignore(p, s) || bloque;
}
/* signal adresse au processus : un fil qui ne le bloque pas s'en charge */
int signal_info(struct proc *p, int s, const siginfo_t *info)
{
    if (!p || p->etat == LIBRE || p->etat == ZOMBIE) return 0;
    if (!recevable(p, s)) return 0;
    if (s >= SIGRTMIN) {
        if (p->nfile >= SIGQUEUE_MAX) return -EAGAIN;
        p->file[p->nfile] = *info; p->file[p->nfile++].si_signo = s;
    } else if (!(p->pending & BIT(s))) p->info[s] = *info;
    p->pending |= BIT(s);
    for (int i = 0; i < NFIL; i++) if (du_processus(&fils[i], p) && veut(&fils[i], s) && fils[i].etat == F_PRET) return 0;
    for (int i = 0; i < NFIL; i++) if (du_processus(&fils[i], p) && veut(&fils[i], s)) { interrompt(&fils[i]); break; }
    return 0;
}
