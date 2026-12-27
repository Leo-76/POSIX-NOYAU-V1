long sys_fcntl(int fd, int cmd, long arg)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    switch (cmd) {
    case F_GETLK: case F_SETLK: case F_SETLKW: return verrou_fcntl(f, cmd, (u64)arg);
    case F_DUPFD: return dup_depuis(fd, (int)arg);
    case F_GETFD: return (cur->cloexec >> fd) & 1;
    case F_SETFD: if (arg & FD_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd); return 0;
    case F_GETFL: return f->flags & (O_ACCMODE | O_APPEND | O_NONBLOCK);
    case F_SETFL: f->flags = (f->flags & ~(O_APPEND | O_NONBLOCK)) | (arg & (O_APPEND | O_NONBLOCK)); return 0;
    }
    return -EINVAL;
}
