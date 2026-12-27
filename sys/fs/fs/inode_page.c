static u8 *page_de(struct inode *ip, u64 n, int cree)
{
    if (n >= 512) return NULL;
    if (!ip->pages) { if ((!cree && !ip->disque) || !(ip->pages = page_alloc())) return NULL; }
    if (!ip->pages[n]) {
        int sur_disque = ip->disque && disque_present(ip, n);
        if ((cree || sur_disque) && (ip->pages[n] = (u64)page_alloc()) && sur_disque) disque_lit(ip, n, (void *)ip->pages[n]);
    }
    return (u8 *)ip->pages[n];
}
u8 *inode_page(struct inode *ip, u64 n) { return page_de(ip, n, 1); }
