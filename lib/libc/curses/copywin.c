/* ---------- recopies ---------- */
int copywin(const WINDOW *s, WINDOW *d, int sy, int sx, int dy, int dx, int dy2, int dx2, int transparent)
{
    if (sy < 0 || sx < 0 || dy < 0 || dx < 0 || dy2 >= d->ly || dx2 >= d->lx || dy2 < dy || dx2 < dx
        || sy + dy2 - dy >= s->ly || sx + dx2 - dx >= s->lx) return ERR;
    for (int y = 0; y <= dy2 - dy; y++)
        for (int x = 0; x <= dx2 - dx; x++) {
            chtype c = s->l[sy + y][sx + x];
            if (!transparent || (c & A_CHARTEXT) != ' ') d->l[dy + y][dx + x] = c;
        }
    apres_ecriture(d);
    return OK;
}
