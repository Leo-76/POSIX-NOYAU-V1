void inode_tronque(struct inode *ip, u64 taille)
{
    if (taille < ip->size) {
        if (ip->pages) for (u64 n = (taille + PAGE - 1) / PAGE; n < 512; n++)
            if (ip->pages[n]) { page_free((void *)ip->pages[n]); ip->pages[n] = 0; }
        if (ip->disque) disque_tronque(ip, taille);
        u8 *p = taille % PAGE ? page_de(ip, taille / PAGE, 0) : NULL;
        if (p) { memset(p + taille % PAGE, 0, PAGE - taille % PAGE); if (ip->disque) disque_ecrit(ip, taille / PAGE, p); }
    }
    ip->size = taille; ip->mtime = ip->ctime = maintenant();
    disque_inode(ip);
}
