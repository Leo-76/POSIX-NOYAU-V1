static int vers_fichier(const char *nom, WINDOW *w)
{
    FILE *f = fopen(nom, "w");
    if (!f) return ERR;
    int r = putwin(w, f);
    return fclose(f) ? ERR : r;
}
int scr_dump(const char *nom) { return E->voulu ? vers_fichier(nom, E->cour) : ERR; }
