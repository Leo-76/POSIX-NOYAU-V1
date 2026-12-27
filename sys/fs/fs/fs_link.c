int fs_link(const char *ancien, const char *neuf)
{
    struct inode *ip, *d; char nom[NAME_MAX + 1];
    int r = lnamei(ancien, &ip);
    if (r) return r;
    if (S_ISDIR(ip->mode)) return -EPERM;
    if ((r = nouveau_nom(neuf, &d, nom))) return r;
    if (d->disque != ip->disque) return -EXDEV;
    return dir_ajoute(d, nom, ip);
}
