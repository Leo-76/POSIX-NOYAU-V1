/* droit de retirer ip du repertoire d (bit collant inclus) */
static int retirable(struct inode *d, struct inode *ip)
{
    int r = permission(d, W_OK | X_OK);
    if (r) return r;
    if ((d->mode & S_ISVTX) && cur->euid && cur->euid != ip->uid && cur->euid != d->uid) return -EPERM;
    return 0;
}
static int cible(const char *p, struct inode **d, struct inode **ip, char *nom)
{
    int r = nameiparent(p, d, nom);
    if (r) return r == -EEXIST ? -EBUSY : r;
    if (!strcmp(nom, ".") || !strcmp(nom, "..")) return -EINVAL;
    if (dir_cherche(*d, nom, ip)) return -ENOENT;
    if (*ip == point_montage && racine_disque) return -EBUSY;
    return retirable(*d, *ip);
}
int fs_unlink(const char *p)
{
    struct inode *d, *ip; char nom[NAME_MAX + 1];
    int r = cible(p, &d, &ip, nom);
    if (r) return r;
    if (S_ISDIR(ip->mode)) return -EPERM;
    dir_retire(d, nom); ilibere(ip);
    return 0;
}
