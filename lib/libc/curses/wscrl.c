static chtype habille(WINDOW *w, chtype c)
{
    chtype a = (c & A_ATTRIBUTES) | w->attr;
    if ((c & (A_CHARTEXT | A_ALTCHARSET)) == ' ') c = w->fond & A_CHARTEXT, a |= w->fond & A_ATTRIBUTES;
    else a |= w->fond & A_ATTRIBUTES & ~((a & A_COLOR) ? A_COLOR : 0);
    return (c & A_CHARTEXT) | a;
}
static void blancs(WINDOW *w, int y, int de, int a) { for (int x = de; x < a; x++) w->l[y][x] = w->fond; }
static void decale(WINDOW *w, int haut, int bas, int n)
{
    int h = bas - haut + 1;
    if (n > h) n = h;
    if (n < -h) n = -h;
    if (n > 0) for (int y = haut; y <= bas; y++) { if (y + n <= bas) memcpy(w->l[y], w->l[y + n], w->lx * sizeof(chtype)); else blancs(w, y, 0, w->lx); }
    else for (int y = bas; y >= haut; y--) { if (y + n >= haut) memcpy(w->l[y], w->l[y + n], w->lx * sizeof(chtype)); else blancs(w, y, 0, w->lx); }
}
int wscrl(WINDOW *w, int n) { if (!w->scroll) return ERR; decale(w, w->haut, w->bas, n); apres_ecriture(w); return OK; }
