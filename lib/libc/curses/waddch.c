static int a_la_ligne(WINDOW *w)
{
    if (w->cy == w->bas && w->scroll) decale(w, w->haut, w->bas, 1);
    else if (w->cy < w->ly - 1) w->cy++;
    else return ERR;
    w->cx = 0;
    return OK;
}
static int pose(WINDOW *w, chtype c)
{
    unsigned ch = c & A_CHARTEXT;
    if (!(c & A_ALTCHARSET)) {
        if (ch == '\n') { blancs(w, w->cy, w->cx, w->lx); return a_la_ligne(w); }
        if (ch == '\r') { w->cx = 0; return OK; }
        if (ch == '\b') { if (w->cx) w->cx--; return OK; }
        if (ch == '\t') { do { if (pose(w, ' ' | (c & A_ATTRIBUTES)) == ERR) return ERR; } while (w->cx % TABSIZE); return OK; }
        if (ch < 32 || ch == 127) {
            if (pose(w, '^' | (c & A_ATTRIBUTES)) == ERR) return ERR;
            return pose(w, (ch == 127 ? '?' : ch + 64) | (c & A_ATTRIBUTES));
        }
    }
    w->l[w->cy][w->cx] = habille(w, c);
    if (w->cx < w->lx - 1) { w->cx++; return OK; }
    return a_la_ligne(w);
}
int waddch(WINDOW *w, chtype c) { int r = pose(w, c); apres_ecriture(w); return r; }
