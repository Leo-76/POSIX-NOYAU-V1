int delwin(WINDOW *w)
{
    if (!w) return ERR;
    if (!w->fille) for (int y = 0; y < w->ly; y++) free(w->l[y]);
    if (w->vue) { for (int y = 0; y < w->ly; y++) free(w->vue[y]); free(w->vue); }
    free(w->l); free(w->marque); free(w);
    return OK;
}
