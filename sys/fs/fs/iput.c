static void ilibere(struct inode *ip)
{
    if (ip->nlink || ip->refs) return;
    inode_tronque(ip, 0);
    if (ip->pages) page_free(ip->pages);
    xattr_oublie(ip->ino);
    ip->pages = NULL; ip->utilise = 0;
    disque_inode(ip);
}
void iput(struct inode *ip) { if (ip) { ip->refs--; ilibere(ip); } }
