/* dernier descripteur ferme : raccrochage (maitre) ou un esclave de moins */
void tty_ferme(struct file *f)
{
    if (f->tty) {
        struct tty *t = &ttys[f->tty];
        if (!--t->ouverts) reveiller(t->sortie);
        return;
    }
    if (!f->ip || !S_ISCHR(f->ip->mode) || f->ip->rdev < RDEV_MAITRE || f->ip->rdev >= RDEV_MAITRE + NPTY) return;
    int n = (int)(f->ip->rdev - RDEV_MAITRE);
    struct tty *t = &ttys[1 + n];
    if (t->fg) { signal_groupe(t->fg, SIGHUP); signal_groupe(t->fg, SIGCONT); }
    t->maitre = t->session = t->fg = t->suspendu = 0;
    t->lu = t->ecrit; t->nl = 0;
    reveiller(t->pret); reveiller(t->sortie); reveiller(&t->suspendu);
    esclave_rend(n, 0, 0, 0600);
}
