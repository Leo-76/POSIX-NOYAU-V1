int wchgat(WINDOW *w, int n, attr_t a, short p, const void *o)
{
    for (int x = w->cx; x < w->lx && n; x++, n--) w->l[w->cy][x] = (w->l[w->cy][x] & (A_CHARTEXT | A_ALTCHARSET)) | (a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p);
    apres_ecriture(w);
    return OK;
}
