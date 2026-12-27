static void retire_dir(struct inode *d, const char *nom, struct inode *ip)
{
    dir_retire(ip, ".");
    dir_retire(ip, "..");            /* d perd un lien */
    dir_retire(d, nom);
    ilibere(ip);
}
int fs_rmdir(const char *p)
{
    struct inode *d, *ip; char nom[NAME_MAX + 1];
    int r = cible(p, &d, &ip, nom);
    if (r) return r;
    if (!S_ISDIR(ip->mode)) return -ENOTDIR;
    if (!dir_vide(ip)) return -ENOTEMPTY;
    retire_dir(d, nom, ip);
    return 0;
}
