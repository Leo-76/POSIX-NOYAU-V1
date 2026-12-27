int start_color(void)
{
    if (!has_colors()) return ERR;
    COLORS = tigetnum("colors"); COLOR_PAIRS = 64; E->couleurs = COLORS; E->npaires = 64; E->paires[0][0] = COLOR_WHITE;
    return OK;
}
