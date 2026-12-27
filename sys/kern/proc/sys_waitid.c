long sys_waitid(int genre, int id, u64 uinfo, int options)
{
    if (genre < P_ALL || genre > P_PGID || (options & ~(WNOHANG | WSTOPPED | WEXITED | WCONTINUED | WNOWAIT))
        || !(options & (WSTOPPED | WEXITED | WCONTINUED))) return -EINVAL;
    if ((genre == P_PID && id <= 0) || (genre == P_PGID && id < 0)) return -EINVAL;
    if (genre == P_PGID && !id) id = cur->pgid;
    if (uinfo && !user_ok(uinfo, sizeof(siginfo_t), 1)) return -EFAULT;
    struct proc *p; int quoi;
    long r = attend(genre, id, options, &p, &quoi);
    if (r < 0) return r;
    siginfo_t i; memset(&i, 0, sizeof i);
    if (r) {
        i.si_signo = SIGCHLD; i.si_code = quoi; i.si_pid = p->pid; i.si_uid = p->uid;
        i.si_status = quoi == CLD_STOPPED ? p->sig_arret : quoi == CLD_CONTINUED ? SIGCONT
                    : quoi == CLD_KILLED ? p->statut & 0x7f : p->statut >> 8;
        if (!(options & WNOWAIT)) consomme(p, quoi);
    }
    return uinfo && copyout(uinfo, &i, sizeof i) ? -EFAULT : 0;
}
