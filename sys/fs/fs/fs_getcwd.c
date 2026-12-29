int fs_getcwd(struct inode *d, char *buf, u64 n)
{
    char t[PATH_MAX]; u64 debut = sizeof t - 1; t[debut] = 0;
    struct inode *limite = ma_racine();
    while (d != limite) {
        if (d == racine) return -ENOENT;          /* hors de la racine du processus */
        struct inode *p; struct entree e; int vu = 0;
        if (racine_disque && d == racine_disque) d = point_montage;      /* son nom est celui du point de montage */
        if (dir_cherche(d, "..", &p)) return -ENOENT;
        for (u64 o = 0; o < p->size && !vu; o += sizeof e) {
            inode_lit(p, &e, o, sizeof e);
            vu = e.ino == d->ino && strcmp(e.nom, ".") && strcmp(e.nom, "..");
        }
        if (!vu) return -ENOENT;
        u64 l = strlen(e.nom);
        if (l + 1 > debut) return -ENAMETOOLONG;
        debut -= l; memcpy(t + debut, e.nom, l); t[--debut] = '/';
        d = p;
    }
    if (debut == sizeof t - 1) t[--debut] = '/';
    if (sizeof t - debut > n) return -ERANGE;
    memcpy(buf, t + debut, sizeof t - debut);
    return (int)(sizeof t - debut);
}
