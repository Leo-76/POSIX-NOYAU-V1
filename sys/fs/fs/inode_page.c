static u8 *page_de(struct inode *ip, u64 n, int cree)
{
    if (n >= TAILLE_MAX / PAGE || (ip->disque && n >= 512)) return NULL;    /* le disque : un seul niveau */
    if (!ip->pages) { if ((!cree && !ip->disque) || !(ip->pages = page_alloc())) return NULL; }
    u64 *index = (u64 *)ip->pages[n / 512];
    if (!index) {
        if (!cree && !ip->disque) return NULL;
        if (!(index = page_alloc())) return NULL;
        ip->pages[n / 512] = (u64)index;
    }
    if (!index[n % 512]) {
        int sur_disque = ip->disque && disque_present(ip, n);
        if ((cree || sur_disque) && (index[n % 512] = (u64)page_alloc()) && sur_disque) disque_lit(ip, n, (void *)index[n % 512]);
    }
    return (u8 *)index[n % 512];
}
u8 *inode_page(struct inode *ip, u64 n) { return page_de(ip, n, 1); }
