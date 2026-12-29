/* ouverture d'une FIFO : bloque jusqu'a la presence de l'autre extremite */
static int fifo_ouvre(struct file *f, struct inode *ip)
{
    if (!ip->pipe && !(ip->pipe = pipe_alloue())) return -ENFILE;
    struct pipe *p = f->pipe = ip->pipe;
    int mode = f->flags & O_ACCMODE;
    if (mode != O_WRONLY) p->lecteurs++, p->ouv_l++;
    if (mode != O_RDONLY) p->ecrivains++, p->ouv_e++;
    reveiller(p);
    if (mode == O_RDWR) return 0;
    if (f->flags & O_NONBLOCK) return mode == O_WRONLY && !p->lecteurs ? -ENXIO : 0;
    u32 vu = mode == O_RDONLY ? p->ouv_e : p->ouv_l;
    while (!(mode == O_RDONLY ? p->ecrivains : p->lecteurs) && vu == (mode == O_RDONLY ? p->ouv_e : p->ouv_l))
        if (dormir(p)) return -ERESTART;
    return 0;
}

long sys_open(const char *chemin, int flags, u32 mode)
{
    struct inode *ip; int r, cree = 0;
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    char but[PATH_MAX];
    if (flags & (O_NOFOLLOW | O_EXCL)) {
        r = lnamei(chemin, &ip);
        if (!r && S_ISLNK(ip->mode) && !(flags & O_CREAT)) return -ELOOP;
        if (!r && S_ISLNK(ip->mode) && !(flags & O_EXCL)) return -ELOOP;
    } else {
        if ((flags & O_CREAT) && (r = fs_suit_final(chemin, but))) return r;
        if (flags & O_CREAT) chemin = but;
        r = namei(chemin, &ip);
    }
    if (r == -ENOENT && (flags & O_CREAT)) {
        if ((r = fs_cree(chemin, S_IFREG | (mode & 07777 & ~cur->umask), 0, &ip))) return r;
        cree = 1;
    } else if (r) return r;
    else if ((flags & O_CREAT) && (flags & O_EXCL)) return -EEXIST;
    int acc = flags & O_ACCMODE;
    if (S_ISDIR(ip->mode) && (acc != O_RDONLY || (flags & O_CREAT))) return -EISDIR;
    if ((flags & O_DIRECTORY) && !S_ISDIR(ip->mode)) return -ENOTDIR;
    if (!cree && (r = permission(ip, acc == O_RDONLY ? R_OK : acc == O_WRONLY ? W_OK : R_OK | W_OK))) return r;
    if (S_ISSOCK(ip->mode)) return -ENXIO;          /* une prise ne s'ouvre pas */
    struct file *f = file_alloue();
    if (!f) return -ENFILE;
    f->flags = flags; f->ip = iget(ip);
    if (S_ISFIFO(ip->mode)) {
        if ((r = fifo_ouvre(f, ip))) { file_ferme(f); return r; }
    } else if (S_ISCHR(ip->mode)) {
        if ((r = ip->rdev == RDEV_PTMX ? pty_ouvre_maitre(f) : tty_ouvre(f, flags))) { file_ferme(f); return r; }
    } else if ((flags & O_TRUNC) && S_ISREG(ip->mode) && acc != O_RDONLY) { inode_tronque(ip, 0); droits_abaisse(ip); }
    cur->fd[fd] = f;
    if (flags & O_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd);
    return fd;
}
