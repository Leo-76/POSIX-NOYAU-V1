/* prepare la creation d'une entree dans le repertoire parent */
static int nouveau_nom(const char *p, struct inode **d, char *nom)
{
    int r = nameiparent(p, d, nom);
    if (r) return r;
    if (!(*d)->nlink) return -ENOENT;                 /* repertoire deja supprime */
    if (!dir_cherche(*d, nom, NULL)) return -EEXIST;
    return permission(*d, W_OK | X_OK);
}
int fs_cree(const char *p, u32 mode, u32 rdev, struct inode **res)
{
    struct inode *d, *ip; char nom[NAME_MAX + 1];
    int r = nouveau_nom(p, &d, nom);
    if (r) return r;
    if (!(ip = ialloc(mode, d->disque))) return -ENOSPC;
    ip->rdev = rdev;
    if (d->mode & S_ISGID) {                /* repertoire set-gid : le groupe se transmet */
        ip->gid = d->gid;
        if (S_ISDIR(mode)) ip->mode |= S_ISGID;
        disque_inode(ip);
    }
    if ((r = dir_ajoute(d, nom, ip))) { ilibere(ip); return r; }
    if (res) *res = ip;
    return 0;
}
