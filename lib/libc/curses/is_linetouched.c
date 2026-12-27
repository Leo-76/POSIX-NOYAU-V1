bool is_linetouched(WINDOW *w, int y)
{
    if (y < 0 || y >= w->ly) return 0;
    return w->marque[y] || !w->vue || !w->vue[y] || memcmp(w->vue[y], w->l[y], w->lx * sizeof(chtype));
}
