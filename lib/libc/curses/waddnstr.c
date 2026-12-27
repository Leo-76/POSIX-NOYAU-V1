int waddnstr(WINDOW *w, const char *s, int n)
{
    int r = OK;
    for (; *s && n && r == OK; s++, n--) r = pose(w, (unsigned char)*s);
    apres_ecriture(w);
    return r;
}
