SCREEN *set_term(SCREEN *n)
{
    struct ecran *avant = E;
    if (!n) return avant;
    vide_sortie(); retient();
    E = n;
    stdscr = E->std; curscr = E->cour; COLORS = E->couleurs; COLOR_PAIRS = E->npaires;
    if (E->term) { set_curterm(E->term); LINES = E->std->ly; COLS = E->colonnes; }
    return avant;
}
