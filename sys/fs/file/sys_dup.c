static long dup_depuis(int fd, int min)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (min < 0 || min >= (int)cur->lim[4].cur) return -EINVAL;
    int n = fd_libre(min);
    if (n >= 0) { cur->fd[n] = f; f->refs++; cur->cloexec &= ~(1u << n); }
    return n;
}
long sys_dup(int fd) { return dup_depuis(fd, 0); }
