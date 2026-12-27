static int par_nom(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
int glob(const char *motif, int drapeaux, int (*erreur)(const char *, int), glob_t *g)
{
    if (!(drapeaux & GLOB_APPEND)) { g->gl_pathc = 0; g->gl_pathv = NULL; g->__cap = 0; if (!(drapeaux & GLOB_DOOFFS)) g->gl_offs = 0; }
    if (!g->gl_pathv) {
        g->__cap = g->gl_offs + 16;
        if (!(g->gl_pathv = calloc(g->__cap, sizeof *g->gl_pathv))) return GLOB_NOSPACE;
    }
    size_t avant = g->gl_pathc;
    char chemin[PATH_MAX];
    int r = *motif ? developpe(chemin, 0, motif, drapeaux, erreur, g) : 0;
    if (r) return r;
    if (g->gl_pathc == avant) return drapeaux & GLOB_NOCHECK ? ajoute_chemin(g, motif, "") : GLOB_NOMATCH;
    if (!(drapeaux & GLOB_NOSORT)) qsort(g->gl_pathv + g->gl_offs + avant, g->gl_pathc - avant, sizeof(char *), par_nom);
    return 0;
}
