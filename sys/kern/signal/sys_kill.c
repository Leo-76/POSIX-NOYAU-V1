int signal_permis(struct proc *, int);
static int permis(struct proc *p, int s)
{
    return cur->euid == 0 || cur->uid == p->uid || cur->euid == p->uid || cur->uid == p->suid || cur->euid == p->suid
        || (s == SIGCONT && p->sid == cur->sid);
}
long sys_kill(int pid, int s)
{
    if (s < 0 || s >= NSIG) return -EINVAL;
    int vus = 0, envoyes = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE) continue;
        if (pid > 0 ? p->pid != pid : pid == 0 ? p->pgid != cur->pgid : pid == -1 ? (p->pid == 1 || p == cur) : p->pgid != -pid)
            continue;
        vus++;
        if (!permis(p, s)) continue;
        envoyes++;
        if (s) signal_envoie(p, s);
    }
    return !vus ? -ESRCH : !envoyes ? -EPERM : 0;
}
