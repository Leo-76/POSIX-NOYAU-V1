static int superpose(const WINDOW *s, WINDOW *d, int transparent)
{
    int y1 = s->by > d->by ? s->by : d->by, x1 = s->bx > d->bx ? s->bx : d->bx;
    int y2 = (s->by + s->ly < d->by + d->ly ? s->by + s->ly : d->by + d->ly) - 1;
    int x2 = (s->bx + s->lx < d->bx + d->lx ? s->bx + s->lx : d->bx + d->lx) - 1;
    if (y2 < y1 || x2 < x1) return ERR;
    return copywin(s, d, y1 - s->by, x1 - s->bx, y1 - d->by, x1 - d->bx, y2 - d->by, x2 - d->bx, transparent);
}
int overlay(const WINDOW *s, WINDOW *d) { return superpose(s, d, 1); }
