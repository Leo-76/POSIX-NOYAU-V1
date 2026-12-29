long sys_dup2(int a, int b)
{
    struct file *f = fd_get(a);
    if (!f || b < 0 || (u64)b >= cur->lim[4].cur) return -EBADF;
    if (a == b) return b;
    if (cur->fd[b]) sys_close(b);
    cur->fd[b] = f; f->refs++; cur->cloexec &= ~(1u << b);
    return b;
}
