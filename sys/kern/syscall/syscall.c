void syscall(struct cadre *c)
{
    u64 num = c->rax;
    moi->tf = c;
    if (num == SYS_sigreturn) { sys_sigreturn(c); signaux_livre(c, -1); return; }
    struct trace_appel t;
    int suivi = cur->trace != NULL;
    if (suivi) {
        trace_prend(&t, c);
        if (num == SYS_exit) trace_ecrit(&t, 0);    /* ne revient pas */
    }
    long r = appel(c);
    if (suivi) trace_ecrit(&t, r);
    if ((num != SYS_execve && num != SYS_execveat) || r) c->rax = r;
    signaux_livre(c, (int)num);
}
