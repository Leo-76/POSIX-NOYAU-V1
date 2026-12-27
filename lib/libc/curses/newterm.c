static void retient(void) { E->couleurs = COLORS; E->npaires = COLOR_PAIRS; if (E->std) E->std = stdscr; }
SCREEN *newterm(const char *type, FILE *sor, FILE *ent)
{
    struct ecran *avant = E, *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    retient();
    n->visible = 1; n->pos_y = -1; n->echo_mode = 1; n->fini = 1;
    E = n; COLORS = COLOR_PAIRS = 0;
    if (prepare(type, sor, ent) != OK) { E = avant; free(n); set_term(avant); return NULL; }
    return n;
}
