/* ---------- fenetres dans des fichiers : format propre a ce systeme ---------- */
int putwin(WINDOW *w, FILE *f)
{
    int t[10] = { w->ly, w->lx, w->by, w->bx, w->cy, w->cx, (int)w->attr, (int)w->fond, w->scroll, w->keypad };
    if (fwrite("NCW1", 1, 4, f) != 4 || fwrite(t, sizeof *t, 10, f) != 10) return ERR;
    for (int y = 0; y < w->ly; y++) if (fwrite(w->l[y], sizeof(chtype), w->lx, f) != (size_t)w->lx) return ERR;
    return OK;
}
