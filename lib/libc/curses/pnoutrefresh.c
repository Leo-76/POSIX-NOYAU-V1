int pnoutrefresh(WINDOW *p, int py, int px, int sy1, int sx1, int sy2, int sx2)
{
    if (!p->tampon || !E->voulu) return ERR;
    if (py < 0) py = 0;
    if (px < 0) px = 0;
    if (sy1 < 0) sy1 = 0;
    if (sx1 < 0) sx1 = 0;
    if (sy2 >= LINES || sx2 >= COLS || sy2 < sy1 || sx2 < sx1 || py >= p->ly || px >= p->lx) return ERR;
    for (int y = 0; sy1 + y <= sy2 && py + y < p->ly; y++)
        for (int x = 0; sx1 + x <= sx2 && px + x < p->lx; x++) E->voulu->l[E->marge + sy1 + y][sx1 + x] = p->l[py + y][px + x];
    if (p->cy >= py && p->cy - py <= sy2 - sy1 && p->cx >= px && p->cx - px <= sx2 - sx1)
        E->voulu->cy = E->marge + sy1 + p->cy - py, E->voulu->cx = sx1 + p->cx - px;
    note_vue(p);
    return OK;
}
