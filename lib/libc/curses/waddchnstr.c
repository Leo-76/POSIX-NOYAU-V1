/* les chaines de chtype s'ecrivent sans deplacer le curseur, jusqu'au bord */
int waddchnstr(WINDOW *w, const chtype *s, int n)
{
    for (int x = w->cx; x < w->lx && n && *s; x++, s++, n--) w->l[w->cy][x] = *s;
    apres_ecriture(w);
    return OK;
}
