/* ouverture d'un terminal : le cote esclave doit avoir son maitre et etre deverrouille */
int tty_ouvre(struct file *f, int drapeaux)
{
    u32 rdev = f->ip->rdev;
    if (rdev < RDEV_ESCLAVE || rdev >= RDEV_ESCLAVE + NPTY) return 0;
    struct tty *t = &ttys[1 + rdev - RDEV_ESCLAVE];
    if (!t->maitre || t->verrou) return -EIO;
    t->ouverts++; t->deja_ouvert = 1; f->tty = (int)(rdev - RDEV_ESCLAVE) + 1;
    /* un chef de session sans terminal prend celui-ci, sauf O_NOCTTY */
    if (!(drapeaux & O_NOCTTY) && cur->sid == cur->pid && !t->session && controle() == CONSOLE && CONSOLE->session != cur->sid)
        t->session = cur->sid, t->fg = cur->pgid;
    return 0;
}
