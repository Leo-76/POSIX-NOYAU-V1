/* un fichier modifie par un autre que root perd ses bits set-uid et set-gid */
void droits_abaisse(struct inode *ip)
{
    if (!cur || !cur->euid || !S_ISREG(ip->mode) || !(ip->mode & (S_ISUID | S_ISGID))) return;
    ip->mode &= ~(S_ISUID | S_ISGID); ip->ctime = maintenant();
    disque_inode(ip);
}
int permission(struct inode *ip, int masque)
{
    if (!cur) return 0;          /* installation au demarrage */
    if (cur->euid == 0) {
        if ((masque & X_OK) && !S_ISDIR(ip->mode) && !(ip->mode & 0111)) return -EACCES;
        return 0;
    }
    int bits = cur->euid == ip->uid ? ip->mode >> 6 : membre(ip->gid) ? ip->mode >> 3 : ip->mode;
    return (masque & ~bits & 7) ? -EACCES : 0;
}
