static int dir_position(struct inode *d, const char *nom, u64 *pos, struct entree *e)
{
    for (u64 o = 0; o < d->size; o += sizeof *e) {
        inode_lit(d, e, o, sizeof *e);
        if (e->ino && !strcmp(e->nom, nom)) { *pos = o; return 0; }
    }
    return -ENOENT;
}
int dir_retire(struct inode *d, const char *nom)
{
    struct entree e; u64 o;
    if (dir_position(d, nom, &o, &e)) return -ENOENT;
    struct inode *ip = &inodes[e.ino - 1];
    memset(&e, 0, sizeof e);
    inode_ecrit(d, &e, o, sizeof e);
    ip->nlink--; ip->ctime = maintenant();
    disque_inode(ip);
    if (strcmp(nom, ".") && strcmp(nom, "..")) {
        inotify_note(d, IN_DELETE | (S_ISDIR(ip->mode) ? IN_ISDIR : 0), nom);
        if (ip->nlink <= (S_ISDIR(ip->mode) ? 1u : 0u)) inotify_note(ip, IN_DELETE_SELF, "");
    }
    return 0;
}
