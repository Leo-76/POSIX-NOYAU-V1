WINDOW *getwin(FILE *f)
{
    char m[4]; int t[10];
    if (fread(m, 1, 4, f) != 4 || memcmp(m, "NCW1", 4) || fread(t, sizeof *t, 10, f) != 10 || t[0] <= 0 || t[1] <= 0 || t[0] > 2000 || t[1] > 2000) return NULL;
    WINDOW *w = cree_pleine(t[0], t[1], t[2], t[3]);
    if (!w) return NULL;
    w->cy = t[4]; w->cx = t[5]; w->attr = t[6]; w->fond = t[7]; w->scroll = t[8]; w->keypad = t[9];
    for (int y = 0; y < w->ly; y++) if (fread(w->l[y], sizeof(chtype), w->lx, f) != (size_t)w->lx) { delwin(w); return NULL; }
    return w;
}
