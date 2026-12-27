void trace_arrete(struct proc *p)
{
    if (p->trace) { iput(p->trace); p->trace = NULL; }
}
/* fd : un fichier ordinaire ouvert en ecriture ; -1 arrete la trace */
long sys_trace(int fd)
{
    if (fd == -1) { trace_arrete(cur); return 0; }
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (!f->ip || !S_ISREG(f->ip->mode) || (f->flags & O_ACCMODE) == O_RDONLY) return -EINVAL;
    struct inode *ip = iget(f->ip);
    trace_arrete(cur);
    cur->trace = ip;
    return 0;
}
