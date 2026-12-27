struct inode *ialloc(u32 mode, int disque)
{
    for (int i = disque ? NRAM : 0; i < (disque ? NINODE : NRAM); i++) if (!inodes[i].utilise) {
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
