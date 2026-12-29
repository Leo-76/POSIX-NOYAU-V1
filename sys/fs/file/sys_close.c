long sys_close(int fd)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    cur->fd[fd] = NULL; cur->cloexec &= ~(1u << fd);
    knote_fdclose(fd);
    file_ferme(f);
    return 0;
}
