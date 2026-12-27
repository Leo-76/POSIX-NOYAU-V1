void signal_envoie(struct proc *p, int s)
{
    siginfo_t i; memset(&i, 0, sizeof i);
    i.si_signo = s; i.si_code = SI_USER;
    if (cur) { i.si_pid = cur->pid; i.si_uid = cur->uid; }
    signal_info(p, s, &i);
}
