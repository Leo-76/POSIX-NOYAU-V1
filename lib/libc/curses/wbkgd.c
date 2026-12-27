int wbkgd(WINDOW *w, chtype c)
{
    chtype avant = w->fond;
    wbkgdset(w, c);
    for (int y = 0; y < w->ly; y++) for (int x = 0; x < w->lx; x++)
        w->l[y][x] = w->l[y][x] == avant ? w->fond : (w->l[y][x] & ~(avant & A_ATTRIBUTES)) | (w->fond & A_ATTRIBUTES);
    apres_ecriture(w);
    return OK;
}
