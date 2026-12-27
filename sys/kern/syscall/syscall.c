void syscall(struct cadre *c)
{
    u64 num = c->rax;
    moi->tf = c;
    if (num == SYS_sigreturn) { sys_sigreturn(c); signaux_livre(c, -1); return; }
    long r = appel(c);
    if ((num != SYS_execve && num != SYS_execveat) || r) c->rax = r;
    signaux_livre(c, (int)num);
}
