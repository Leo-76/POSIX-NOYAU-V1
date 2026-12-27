int fs_rename(const char *ancien, const char *neuf)
{
    struct inode *sd, *ip, *dd, *vieux = NULL; char sn[NAME_MAX + 1], dn[NAME_MAX + 1];
    int r = cible(ancien, &sd, &ip, sn);
    if (r) return r;
    if ((r = nameiparent(neuf, &dd, dn))) return r == -EEXIST ? -EBUSY : r;
    if (!strcmp(dn, ".") || !strcmp(dn, "..")) return -EINVAL;
    if (!dd->nlink) return -ENOENT;
    if (dd->disque != ip->disque) return -EXDEV;
    if ((r = permission(dd, W_OK | X_OK))) return r;
    if (S_ISDIR(ip->mode))                   /* pas de repertoire deplace dans lui-meme */
        for (struct inode *a = dd;; ) {
            if (a == ip) return -EINVAL;
            if (a == racine || a == racine_disque || dir_cherche(a, "..", &a)) break;
        }
    if (!dir_cherche(dd, dn, &vieux)) {
        if (vieux == ip) return 0;
        if ((r = retirable(dd, vieux))) return r;
        if (S_ISDIR(ip->mode)) {
            if (!S_ISDIR(vieux->mode)) return -ENOTDIR;
            if (!dir_vide(vieux)) return -ENOTEMPTY;
            retire_dir(dd, dn, vieux);
        } else {
            if (S_ISDIR(vieux->mode)) return -EISDIR;
            dir_retire(dd, dn); ilibere(vieux);
        }
    }
    if ((r = dir_ajoute(dd, dn, ip))) return r;
    dir_retire(sd, sn);
    if (S_ISDIR(ip->mode) && sd != dd) { dir_retire(ip, ".."); dir_ajoute(ip, "..", dd); }
    return 0;
}
