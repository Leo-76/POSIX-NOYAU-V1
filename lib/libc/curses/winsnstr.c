int winsnstr(WINDOW *w, const char *s, int n)
{
    for (int x = w->cx; *s && n && x < w->lx; s++, n--) {
        unsigned char c = *s;
        if (c < 32 || c == 127) { ouvre_case(w, x++, '^'); if (x < w->lx) ouvre_case(w, x++, c == 127 ? '?' : c + 64); }
        else ouvre_case(w, x++, c);
    }
    apres_ecriture(w);
    return OK;
}
