long inode_lit(struct inode *ip, void *d, u64 off, u64 n)
{
    if (off >= ip->size) return 0;
    if (n > ip->size - off) n = ip->size - off;
    for (u64 fait = 0; fait < n;) {
        u64 o = (off + fait) % PAGE, k = PAGE - o;
        if (k > n - fait) k = n - fait;
        u8 *p = page_de(ip, (off + fait) / PAGE, 0);
        if (p) memcpy((u8 *)d + fait, p + o, k); else memset((u8 *)d + fait, 0, k);
        fait += k;
    }
    return (long)n;
}
