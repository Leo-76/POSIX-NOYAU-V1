static WINDOW *depuis_fichier(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (!f) return NULL;
    WINDOW *w = getwin(f);
    fclose(f);
    return w;
}
static int reprend(const char *nom, int dans_voulu, int dans_cour)
{
    WINDOW *w = depuis_fichier(nom);
    if (!w || !E->voulu) return ERR;
    for (int y = 0; y < w->ly && y < E->lignes; y++) for (int x = 0; x < w->lx && x < E->colonnes; x++) {
        if (dans_voulu) E->voulu->l[y][x] = w->l[y][x];
        if (dans_cour) E->cour->l[y][x] = w->l[y][x];
    }
    delwin(w);
    return OK;
}
int scr_restore(const char *nom) { return reprend(nom, 1, 0); }
