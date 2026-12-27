static void slk_peint(void)
{
    WINDOW *w = E->slk_fen;
    if (!w) return;
    static const int groupes[2][3] = { { 3, 5, 8 }, { 4, 8, 8 } };      /* apres quelles etiquettes elargir */
    int n = 8, larg = (w->lx - 9) / 8;
    if (larg > 8) larg = 8;
    if (larg < 1) return;
    int libre = w->lx - n * larg - (n - 1), x = 0;
    for (int i = 0; i < n; i++) {
        int k = strlen(slk_texte[i]);
        if (k > larg) k = larg;
        int av = slk_cadrage[i] == 1 ? (larg - k) / 2 : slk_cadrage[i] == 2 ? larg - k : 0;
        for (int j = 0; j < larg; j++) w->l[0][x + j] = (j >= av && j < av + k ? (unsigned char)slk_texte[i][j - av] : ' ') | slk_a;
        x += larg;
        w->l[0][x < w->lx ? x : w->lx - 1] = ' ';
        x++;
        int fmt = slk_format < 2 ? slk_format : 0;
        if (i + 1 == groupes[fmt][0] || i + 1 == groupes[fmt][1]) x += libre / 2;
    }
}
static int prepare(const char *type, FILE *sor, FILE *ent)
{
    int err;
    E->e = ent ? fileno(ent) : 0; E->s = sor ? fileno(sor) : 1;
    if (setupterm((char *)type, E->s, &err) != OK) return ERR;
    E->term = cur_term;
    if (!cap("cup")) return ERR;
    E->lignes = tigetnum("lines"); E->colonnes = tigetnum("cols");
    if (E->lignes <= 0) E->lignes = 24;
    if (E->colonnes <= 0) E->colonnes = 80;
    if (filtre_une_ligne) E->lignes = 1;
    def_shell_mode();
    E->du_prog = E->du_shell; E->garde = E->du_shell;
    E->du_prog.c_lflag &= ~(ECHO | ECHONL);             /* curses fait lui-meme l'echo */
    E->voulu = cree_pleine(E->lignes, E->colonnes, 0, 0); E->cour = cree_pleine(E->lignes, E->colonnes, 0, 0);
    if (!E->voulu || !E->cour) return ERR;
    int bas = E->lignes, haut = 0;
    E->marge = 0; E->slk_fen = NULL; E->fini = 1;
    if (slk_format >= 0 && bas > 1) {
        E->slk_fen = cree_pleine(1, E->colonnes, --bas, 0);
        E->slk_fen->hors_marge = 1;
    }
    for (int i = 0; i < nretirees && bas - haut > 1; i++) {
        WINDOW *w = cree_pleine(1, E->colonnes, retirees[i].ligne > 0 ? haut++ : --bas, 0);
        w->hors_marge = 1;
        if (retirees[i].f) retirees[i].f(w, E->colonnes);
    }
    E->marge = haut;
    LINES = bas - haut; COLS = E->colonnes;
    E->std = stdscr = cree_pleine(LINES, COLS, 0, 0);
    curscr = E->cour;
    if (!stdscr) return ERR;
    debut_plein_ecran();
    slk_peint();
    if (E->slk_fen) wnoutrefresh(E->slk_fen), E->voulu->cy = E->voulu->cx = 0;
    vide_sortie();
    return OK;
}
