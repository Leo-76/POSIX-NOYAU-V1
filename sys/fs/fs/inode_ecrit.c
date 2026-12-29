long inode_ecrit(struct inode *ip, const void *s, u64 off, u64 n)
{
    u64 fait = 0;
    if (off >= (ip->disque ? 512UL * PAGE : TAILLE_MAX) && n) return -EFBIG;
    while (fait < n) {
        u64 o = (off + fait) % PAGE, k = PAGE - o;
        if (k > n - fait) k = n - fait;
        u8 *p = page_de(ip, (off + fait) / PAGE, 1);
        if (!p) break;
        memcpy(p + o, (const u8 *)s + fait, k);
        if (ip->disque && disque_ecrit(ip, (off + fait) / PAGE, p)) break;
        fait += k;
    }
    if (fait && off + fait > ip->size) ip->size = off + fait;
    if (fait) ip->mtime = ip->ctime = maintenant(), disque_inode(ip);
    if (fait && !S_ISDIR(ip->mode)) inotify_note(ip, IN_MODIFY, "");
    return fait || !n ? (long)fait : -ENOSPC;
}
