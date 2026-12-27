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
