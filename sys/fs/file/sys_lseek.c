static long write_fichier(struct file *f, u64 buf, u64 n)
{
    if (!user_ok(buf, n, 0)) return -EFAULT;
    if (f->kq) return -ENXIO;
    if (f->gl) return gl_ecrit(f, buf, n);
    if (f->pipe) return pipe_ecrit(f, buf, n);
    if (f->sock) return sock_ecrit(f, buf, n);
    struct inode *ip = f->ip;
    if (S_ISCHR(ip->mode)) return tty_de(ip->rdev, NULL) ? tty_ecrit(ip->rdev, buf, n, f->flags & O_NONBLOCK) : ip->rdev >= RDEV_PILOTE ? pilote_ecrit(f, buf, n) : (long)n;
    if (f->flags & O_APPEND) f->off = ip->size;
    if (n && S_ISREG(ip->mode)) {           /* RLIMIT_FSIZE : ecriture partielle, puis SIGXFSZ */
        if (f->off >= cur->lim_fichier) { signal_envoie(cur, SIGXFSZ); return -EFBIG; }
        if (n > cur->lim_fichier - f->off) n = cur->lim_fichier - f->off;
    }
    long r = inode_ecrit(ip, (void *)buf, f->off, n);
    if (r > 0) f->off += r, droits_abaisse(ip);
    return r;
}
long sys_lseek(int fd, long d, int d_ou)
{
    struct file *f = fd_get(fd);
    if (!f) return -EBADF;
    if (f->pipe || f->sock || f->kq || f->gl || (S_ISCHR(f->ip->mode) && !pilote_positionnable(f->ip->rdev))) return -ESPIPE;
    long base = d_ou == SEEK_SET ? 0 : d_ou == SEEK_CUR ? (long)f->off : d_ou == SEEK_END ? (long)f->ip->size : -1;
    if (base < 0 || base + d < 0) return -EINVAL;
    f->off = base + d;
    return (long)f->off;
}
