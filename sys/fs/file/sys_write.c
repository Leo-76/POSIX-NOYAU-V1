static long read_fichier(struct file *f, u64 buf, u64 n)
{
    if (!user_ok(buf, n, 1)) return -EFAULT;
    if (f->kq) return -ENXIO;
    if (f->gl) return gl_lit(f, buf, n);
    if (f->pipe) return pipe_lit(f, buf, n);
    if (f->sock) return sock_lit(f, buf, n);
    struct inode *ip = f->ip;
    if (S_ISCHR(ip->mode)) return tty_de(ip->rdev, NULL) ? tty_lit(ip->rdev, buf, n, f->flags & O_NONBLOCK) : ip->rdev == 3 ? (memset((void *)buf, 0, n), (long)n) : ip->rdev >= RDEV_PILOTE ? pilote_lit(f, buf, n) : 0;
    if (S_ISDIR(ip->mode)) return -EISDIR;
    long r = inode_lit(ip, (void *)buf, f->off, n);
    f->off += r; ip->atime = maintenant();
    return r;
}
static long write_fichier(struct file *f, u64 buf, u64 n);
long sys_write(int fd, u64 buf, u64 n)
{
    struct file *f = fd_get(fd);
    if (!f || !ecrivable(f)) return -EBADF;
    f->refs++; moi->tenu = f;
    long r = write_fichier(f, buf, n);
    moi->tenu = NULL; file_lache(f);
    return r;
}
