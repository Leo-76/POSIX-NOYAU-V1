long sys_fexecve(int fd, u64 argv, u64 envp)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (!f->ip) return -EACCES;
    args.n = args.argc = args.envc = 0;
    int r = ajoute_user(argv, &args.argc);
    if (!r) r = ajoute_user(envp, &args.envc);
    if (r) return r;
    struct inode *ip = iget(f->ip);         /* le descripteur peut etre ferme par exec (FD_CLOEXEC) */
    r = (int)execute("fexecve", ip);
    iput(ip);
    return r;
}
