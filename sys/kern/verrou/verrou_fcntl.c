static int interblocage(int cible)
{
    for (int k = 0; k < NPROC && cible; k++) {
        if (cible == cur->pid) return 1;
        int suivant = 0;
        for (int i = 0; i < NFIL; i++) if (fils[i].etat == F_DORT && fils[i].canal == v && fils[i].p->pid == cible) suivant = attend_pid[fils[i].p - procs];
        cible = suivant;
    }
    return 0;
}
long verrou_fcntl(struct file *f, int cmd, u64 u)
{
    struct flock l;
    if (copyin(&l, u, sizeof l)) return -EFAULT;
    if (!f->ip || !S_ISREG(f->ip->mode)) return -EINVAL;
    long base = l.l_whence == SEEK_SET ? 0 : l.l_whence == SEEK_CUR ? (long)f->off : l.l_whence == SEEK_END ? (long)f->ip->size : -1;
    if (base < 0 || l.l_len < 0 || l.l_start > 0x40000000 || l.l_len > 0x40000000) return -EINVAL;
    long a = base + l.l_start, b = l.l_len ? a + l.l_len - 1 : INFINI;
    if (a < 0 || (l.l_type != F_RDLCK && l.l_type != F_WRLCK && l.l_type != F_UNLCK)) return -EINVAL;
    if (cmd == F_GETLK) {
        struct verrou *c = l.l_type == F_UNLCK ? NULL : conflit(f->ip, l.l_type, a, b);
        if (!c) l.l_type = F_UNLCK;
        else {
            l.l_type = c->type; l.l_whence = SEEK_SET; l.l_start = c->debut;
            l.l_len = c->fin == INFINI ? 0 : c->fin - c->debut + 1; l.l_pid = c->pid;
        }
        return copyout(u, &l, sizeof l);
    }
    int acc = f->flags & O_ACCMODE;
    if ((l.l_type == F_RDLCK && acc == O_WRONLY) || (l.l_type == F_WRLCK && acc == O_RDONLY)) return -EBADF;
    struct verrou *c;
    while (l.l_type != F_UNLCK && (c = conflit(f->ip, l.l_type, a, b))) {
        if (cmd == F_SETLK) return -EAGAIN;
        if (interblocage(c->pid)) return -EDEADLK;
        attend_pid[cur - procs] = c->pid;
        if (dormir(v)) return -ERESTART;
    }
    int r = retire(f->ip, a, b);
    if (r) return r;
    if (l.l_type != F_UNLCK) {
        struct verrou *n = libre();
        if (!n) return -ENOLCK;
        *n = (struct verrou){ f->ip, cur->pid, l.l_type, a, b };
    }
    reveiller(v);
    return 0;
}
