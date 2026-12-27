int winnstr(WINDOW *w, char *s, int n)
{
    int k = 0;
    for (int x = w->cx; x < w->lx && (n < 0 || k < n); x++) s[k++] = w->l[w->cy][x] & A_CHARTEXT;
    s[k] = 0;
    return k;
}
