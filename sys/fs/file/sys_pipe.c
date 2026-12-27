long sys_pipe(u64 ufd)
{
    if (!user_ok(ufd, 8, 1)) return -EFAULT;
    int a = fd_libre(0), b = a < 0 ? a : fd_libre(a + 1);
    if (b < 0) return b;
    struct pipe *p = pipe_alloue();
    struct file *l = file_alloue(), *e = l ? file_alloue() : NULL;
    if (!p || !e) { if (p) pipe_libere(p); if (l) l->refs = 0; return -ENFILE; }
    l->pipe = e->pipe = p; l->flags = O_RDONLY; e->flags = O_WRONLY;
    p->lecteurs = p->ecrivains = 1;
    cur->fd[a] = l; cur->fd[b] = e; cur->cloexec &= ~((1u << a) | (1u << b));
    ((i32 *)ufd)[0] = a; ((i32 *)ufd)[1] = b;
    return 0;
}
