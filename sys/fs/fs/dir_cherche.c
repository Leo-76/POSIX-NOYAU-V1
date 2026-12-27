int dir_cherche(struct inode *d, const char *nom, struct inode **res)
{
    struct entree e;
    for (u64 o = 0; o < d->size; o += sizeof e) {
        inode_lit(d, &e, o, sizeof e);
        if (e.ino && !strcmp(e.nom, nom)) { if (res) *res = &inodes[e.ino - 1]; return 0; }
    }
    return -ENOENT;
}
