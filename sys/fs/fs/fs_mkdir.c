int fs_mkdir(const char *p, u32 mode)
{
    struct inode *d, *ip; char nom[NAME_MAX + 1];
    int r = fs_cree(p, S_IFDIR | mode, 0, &ip);
    if (r) return r;
    nameiparent(p, &d, nom);
    if (dir_ajoute(ip, ".", ip) || dir_ajoute(ip, "..", d)) return -ENOSPC;
    return 0;
}
