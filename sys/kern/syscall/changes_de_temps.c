static int chemin(u64 u, char *k)
{
    int r = copyinstr(k, u, PATH_MAX);
    if (cur->at_n < 2) cur->at_chemin[cur->at_n++] = k;     /* pour les appels *at : voir resout */
    return r < 0 ? r : 0;
}
#define CHEMIN(k, u) char k[PATH_MAX]; if ((r = chemin(u, k))) return r

static long remplit_stat(struct inode *ip, struct file *f, u64 u)
{
    struct stat s;
    memset(&s, 0, sizeof s);
    if (!ip) { s.st_mode = S_IFIFO | 0600; s.st_size = f->pipe->ecrit - f->pipe->lu; }
    else {
        s.st_dev = 1 + ip->disque; s.st_ino = ip->ino; s.st_mode = ip->mode; s.st_nlink = ip->nlink; s.st_uid = ip->uid;
        s.st_gid = ip->gid; s.st_rdev = ip->rdev; s.st_size = ip->size;
        s.st_atime = ip->atime; s.st_mtime = ip->mtime; s.st_ctime = ip->ctime;
    }
    return copyout(u, &s, sizeof s);
}
static long proprietaire(struct inode *ip) { return cur->euid == 0 || cur->euid == ip->uid ? 0 : -EPERM; }

/* getpriority rend nice + NZERO (toujours positif) ; who = 0 designe l'appelant */
static long priorite(int genre, int qui, int pose, int valeur)
{
    if (genre < PRIO_PROCESS || genre > PRIO_USER) return -EINVAL;
    if (!qui) qui = genre == PRIO_PROCESS ? cur->pid : genre == PRIO_PGRP ? cur->pgid : (int)cur->uid;
    if (valeur < -NZERO) valeur = -NZERO;
    if (valeur > NZERO - 1) valeur = NZERO - 1;
    int trouves = 0, mini = NZERO; long r = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || (genre == PRIO_PROCESS ? p->pid : genre == PRIO_PGRP ? p->pgid : (int)p->uid) != qui) continue;
        trouves++;
        if (!pose) { if (p->nice < mini) mini = p->nice; continue; }
        if (cur->euid && cur->euid != p->uid && cur->euid != p->euid) { r = -EPERM; continue; }
        if (cur->euid && valeur < p->nice) { r = -EACCES; continue; }
        p->nice = valeur;
    }
    if (!trouves) return -ESRCH;
    return pose ? r : mini + NZERO;
}
static long systeme_etat(struct inode *ip, u64 u)
{
    struct statvfs s;
    memset(&s, 0, sizeof s);
    s.f_bsize = s.f_frsize = PAGE; s.f_namemax = NAME_MAX; s.f_fsid = 1 + ip->disque;
    if (ip->disque) disque_etat(&s.f_blocks, &s.f_bfree, &s.f_files, &s.f_ffree);
    else {                      /* systeme en memoire : il partage la memoire libre avec les programmes */
        s.f_blocks = pages_totales(); s.f_bfree = pages_libres(); s.f_files = NRAM + NRAM_SUP;
        for (int i = 0; i < NINODE; i++)
            if (i < NRAM || i >= NRAM + NDISQUE_MAX) s.f_ffree += !inode_numero(i + 1)->utilise;
    }
    s.f_bavail = s.f_bfree; s.f_favail = s.f_ffree;
    return copyout(u, &s, sizeof s);
}
/* un utilisateur ordinaire ne voit que ses processus */
static long liste_fichiers(u64 u, u64 max)
{
    u64 n = 0;
    for (int i = 0; i < NPROC; i++) {
        struct proc *p = &procs[i];
        if (p->etat == LIBRE || p->etat == ZOMBIE || (cur->euid && p->uid != cur->uid)) continue;
        for (int k = -1; k < OPEN_MAX + NREGION; k++) {
            struct inode *ip = k < 0 ? p->cwd : k < OPEN_MAX ? (p->fd[k] ? p->fd[k]->ip : NULL) : p->regions[k - OPEN_MAX].ip;
            if (!ip) continue;
            struct fichinfo fi = { p->pid, p->uid, 1 + ip->disque, ip->ino, k < 0 ? 'c' : k < OPEN_MAX ? 'f' : 'm' };
            if (n < max && copyout(u + n * sizeof fi, &fi, sizeof fi)) return -EFAULT;
            n++;
        }
    }
    return (long)n;
}

static long appel(struct cadre *c);
/* point de depart d'un chemin relatif : le repertoire ouvert en dfd (NULL : repertoire courant) */
static long depart_de(u64 dfd, u64 uchemin, struct inode **base)
{
    char premier;
    *base = NULL;
    if ((int)dfd == AT_FDCWD) return 0;
    if (copyin(&premier, uchemin, 1)) return -EFAULT;
    if (premier == '/' || !premier) return 0;
    struct file *f = fd_get((int)dfd);
    if (!f) return -EBADF;
    if (!f->ip || !S_ISDIR(f->ip->mode)) return -ENOTDIR;
    if (!fs_sous_racine(f->ip)) return -EPERM;       /* ouvert avant un chroot */
    *base = f->ip;
    return 0;
}
static long changes_de_temps(struct cadre *c)
{
    struct inode *ip; long r;
    struct timespec t[2] = { { 0, UTIME_NOW }, { 0, UTIME_NOW } };
    if (c->rdx && copyin(t, c->rdx, sizeof t)) return -EFAULT;
    for (int k = 0; k < 2; k++)
        if (t[k].tv_nsec != UTIME_NOW && t[k].tv_nsec != UTIME_OMIT && (t[k].tv_nsec < 0 || t[k].tv_nsec >= 1000000000)) return -EINVAL;
    if (!c->rsi) {                          /* futimens : le fichier ouvert */
        struct file *f = fd_get((int)c->rdi);
        if (!f) return -EBADF;
        if (!(ip = f->ip)) return -EINVAL;
    } else {
        CHEMIN(p, c->rsi);
        if ((r = c->r10 & AT_SYMLINK_NOFOLLOW ? lnamei(p, &ip) : namei(p, &ip))) return r;
    }
    if (t[0].tv_nsec == UTIME_OMIT && t[1].tv_nsec == UTIME_OMIT) return 0;
    if (t[0].tv_nsec == UTIME_NOW && t[1].tv_nsec == UTIME_NOW) { if (proprietaire(ip) && (r = permission(ip, W_OK))) return r; }
    else if ((r = proprietaire(ip))) return r;
    /* les dates des fichiers sont en secondes entieres */
    if (t[0].tv_nsec != UTIME_OMIT) ip->atime = t[0].tv_nsec == UTIME_NOW ? maintenant() : t[0].tv_sec;
    if (t[1].tv_nsec != UTIME_OMIT) ip->mtime = t[1].tv_nsec == UTIME_NOW ? maintenant() : t[1].tv_sec;
    ip->ctime = maintenant();
    disque_inode(ip);
    return 0;
}
