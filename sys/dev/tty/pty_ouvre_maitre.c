/* ---------- pseudo-terminaux ---------- */
static void nom_esclave(char *d, int n) { strlcpy(d, "/dev/pts/0", 16); d[9] = (char)('0' + n); }
static void esclave_rend(int n, u32 uid, u32 gid, u32 mode)
{
    char nom[16]; struct inode *ip;
    nom_esclave(nom, n);
    struct inode *prison = cur ? cur->prac : NULL; if (cur) cur->prac = NULL;     /* /dev est celui de la machine */
    int absent = namei(nom, &ip);
    if (cur) cur->prac = prison;
    if (!absent) ip->uid = uid, ip->gid = gid, ip->mode = S_IFCHR | mode, ip->ctime = maintenant();
}
/* ouverture de /dev/ptmx : le fichier recoit un inode sans nom qui designe le maitre */
int pty_ouvre_maitre(struct file *f)
{
    int n = 0;
    while (n < NPTY && (ttys[1 + n].maitre || ttys[1 + n].ouverts)) n++;
    if (n == NPTY) return -ENOSPC;
    struct inode *ip = ialloc(S_IFCHR | 0600, 0);
    if (!ip) return -ENFILE;
    struct tty *t = &ttys[1 + n];
    tty_neuf(t);
    t->tio.c_oflag = OPOST | ONLCR;
    t->maitre = t->verrou = 1;
    ip->rdev = RDEV_MAITRE + n; ip->nlink = 0;
    iput(f->ip); f->ip = iget(ip);
    esclave_rend(n, cur->uid, cur->egid, 0620);
    return 0;
}
