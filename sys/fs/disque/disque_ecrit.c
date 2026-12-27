int disque_ecrit(struct inode *ip, u64 p, const void *s)
{
    int n = numero(ip);
    if (!indirects[n]) {
        u32 b = bloc_libre();
        if (!b || !(indirects[n] = page_alloc())) return -ENOSPC;
        table[n].indirect = b; ecrit(b, indirects[n]); ecrit_entree(n);
    }
    if (!indirects[n][p]) {
        u32 b = bloc_libre();
        if (!b) return -ENOSPC;
        if (ecrit(b, s)) return -EIO;
        indirects[n][p] = b;
        return ecrit(table[n].indirect, indirects[n]);
    }
    return ecrit(indirects[n][p], s);
}
