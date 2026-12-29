void fs_monte_disque(void)
{
    if (fs_mkdir("/disque", 0755) || namei("/disque", &point_montage)) return;
    racine_disque = disque_monte();
    if (racine_disque) iget(racine_disque), iget(point_montage);
}

int fs_disque_monte(void) { return racine_disque != NULL; }
/* mount : le meme disque, sur /disque */
long fs_monte(void)
{
    if (racine_disque) return -EBUSY;
    if (!point_montage) {
        struct inode *prison = cur->prac; cur->prac = NULL;
        fs_mkdir("/disque", 0755);
        int r = namei("/disque", &point_montage);
        cur->prac = prison;
        if (r) return -ENOENT;
    }
    if (!(racine_disque = disque_monte())) return -EINVAL;
    iget(racine_disque), iget(point_montage);
    return 0;
}
/* umount : refuse tant qu'un fichier ou un dossier courant s'y trouve */
long fs_demonte(void)
{
    if (!racine_disque) return -EINVAL;
    for (int i = 0; i < NDISQUE_MAX; i++) {
        struct inode *ip = inode_numero(NRAM + i + 1);
        if (ip->utilise && ip->refs > (ip == racine_disque)) return -EBUSY;
    }
    disque_demonte();
    racine_disque = NULL;
    iput(point_montage);
    return 0;
}
