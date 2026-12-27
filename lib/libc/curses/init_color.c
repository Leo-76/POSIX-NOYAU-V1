int init_color(short c, short r, short v, short b)
{
    if (!can_change_color() || c < 0 || c > 7 || r < 0 || r > 1000 || v < 0 || v > 1000 || b < 0 || b > 1000) return ERR;
    teintes[c][0] = r; teintes[c][1] = v; teintes[c][2] = b;
    const char *s = cap("initc");
    tputs(tparm(s, (long)c, (long)r, (long)v, (long)b, 0L, 0L, 0L, 0L, 0L), 1, emet); vide_sortie();
    return OK;
}
