/* le changement rapporte est consomme ; un fils termine est recolte */
static void consomme(struct proc *p, int quoi)
{
    if (quoi == CLD_STOPPED) p->arret_signale = 1;
    else if (quoi == CLD_CONTINUED) p->continue_signale = 0;
    else {
        cur->cutime += p->utime + p->cutime; cur->cstime += p->stime + p->cstime;
        libere(p);
    }
}

long sys_wait4(int pid, u64 ustat, int options)
{
    if (ustat && !user_ok(ustat, 4, 1)) return -EFAULT;
    int genre = pid > 0 ? P_PID : pid == -1 ? P_ALL : P_PGID, quoi;
    struct proc *p;
    long r = attend(genre, pid > 0 ? pid : pid == 0 ? cur->pgid : -pid, options | WEXITED, &p, &quoi);
    if (r <= 0) return r;
    int id = p->pid, st = quoi == CLD_STOPPED ? 0x7f | (p->sig_arret << 8) : quoi == CLD_CONTINUED ? 0xffff : p->statut;
    consomme(p, quoi);
    if (ustat && copyout(ustat, &st, 4)) return -EFAULT;
    return id;
}
