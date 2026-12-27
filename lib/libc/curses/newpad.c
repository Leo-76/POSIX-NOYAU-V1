WINDOW *newpad(int ly, int lx)
{
    if (ly <= 0 || lx <= 0) return NULL;
    WINDOW *w = cree_pleine(ly, lx, 0, 0);
    if (w) w->tampon = 1;
    return w;
}
