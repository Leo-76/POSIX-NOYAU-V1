struct inode *ialloc(u32 mode, int disque)
{
    int debut = disque ? NRAM : 0, fin = disque ? NRAM + NDISQUE_MAX : NINODE;
    for (int i = debut; i < fin; i++) if (!inodes[i].utilise && (disque || i < NRAM || i >= NRAM + NDISQUE_MAX)) {
        struct inode *ip = &inodes[i];
        memset(ip, 0, sizeof *ip);
        ip->utilise = 1; ip->disque = disque; ip->ino = i + 1; ip->mode = mode;
        ip->atime = ip->mtime = ip->ctime = maintenant();
        if (cur) { ip->uid = cur->euid; ip->gid = cur->egid; }
        disque_inode(ip);
        return ip;
    }
    return NULL;
}
