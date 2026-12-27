int dir_vide(struct inode *d)
{
    struct entree e;
    for (u64 o = 0; o < d->size; o += sizeof e) {
        inode_lit(d, &e, o, sizeof e);
        if (e.ino && strcmp(e.nom, ".") && strcmp(e.nom, "..")) return 0;
    }
    return 1;
}
