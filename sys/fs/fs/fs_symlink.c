int fs_symlink(const char *contenu_, const char *p)
{
    struct inode *ip; u64 n = strlen(contenu_);
    if (!n) return -ENOENT;
    if (p[0] && p[strlen(p) - 1] == '/') return -ENOENT;
    int r = fs_cree(p, S_IFLNK | 0777, 0, &ip);
    if (r) return r;
    if (inode_ecrit(ip, contenu_, 0, n) != (long)n) { fs_unlink(p); return -ENOSPC; }
    return 0;
}
