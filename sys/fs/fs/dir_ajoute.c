int dir_ajoute(struct inode *d, const char *nom, struct inode *ip)
{
    struct entree e; u64 o;
    for (o = 0; o < d->size; o += sizeof e) { inode_lit(d, &e, o, sizeof e); if (!e.ino) break; }
    memset(&e, 0, sizeof e); e.ino = ip->ino; strlcpy(e.nom, nom, sizeof e.nom);
    if (inode_ecrit(d, &e, o, sizeof e) != sizeof e) return -ENOSPC;
    ip->nlink++; ip->ctime = maintenant();
    disque_inode(ip);
    if (strcmp(nom, ".") && strcmp(nom, "..")) inotify_note(d, IN_CREATE | (S_ISDIR(ip->mode) ? IN_ISDIR : 0), nom);
    return 0;
}
