/* cadre pose sur la pile du programme : adresse de retour, puis de quoi tout restaurer */
struct cadre_signal { u64 retour; struct cadre cadre; u64 masque; siginfo_t info; u8 fpu[512]; };
static u8 fpu_tampon[512] __attribute__((aligned(16)));      /* le noyau n'est pas preemptible */

/* SIGCHLD avec ce qui est arrive au fils */
void signal_fils(struct proc *pere, struct proc *fils_, int code, int statut)
{
    siginfo_t i; memset(&i, 0, sizeof i);
    i.si_signo = SIGCHLD; i.si_code = code; i.si_status = statut; i.si_pid = fils_->pid; i.si_uid = fils_->uid;
    signal_info(pere, SIGCHLD, &i);
}
