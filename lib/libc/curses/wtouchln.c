/* ---------- lignes modifiees ---------- */
int wtouchln(WINDOW *w, int y, int n, int oui)
{
    if (y < 0 || n < 0 || y >= w->ly) return ERR;
    for (; n && y < w->ly; y++, n--) {
        w->marque[y] = oui;
        if (!oui) {                                 /* considerer la ligne comme deja affichee */
            if (!w->vue) w->vue = calloc(w->ly, sizeof *w->vue);
            if (!w->vue) return ERR;
            if (!w->vue[y]) w->vue[y] = malloc(w->lx * sizeof(chtype));
            if (w->vue[y]) memcpy(w->vue[y], w->l[y], w->lx * sizeof(chtype));
        }
    }
    return OK;
}
