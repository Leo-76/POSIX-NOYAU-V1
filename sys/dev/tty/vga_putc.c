static void vga_putc(u8 c)
{
    if (etat == 1) {                                     /* apres ESC */
        etat = 0;
        if (c == '[') { etat = 2; np = prive = 0; memset(par, 0, sizeof par); return; }
        if (c == '(' || c == ')') { etat = c == '(' ? 3 : 4; return; }
        if (c == 'D') descend();
        else if (c == 'E') cx = 0, descend();
        else if (c == 'M') { if (cy == haut) defile(haut, -1); else if (cy) cy--; }
        else if (c == 'H') { if (cx < COLS) taquets[cx] = 1; }
        else if (c == '7') sx = cx, sy = cy;
        else if (c == '8') cx = sx, cy = sy;
        else if (c == 'c') vga_raz();
        curseur();
        return;
    }
    if (etat == 2) {
        if (c >= '0' && c <= '9') { if (!np) np = 1; if (np <= 8 && par[np - 1] < 10000) par[np - 1] = par[np - 1] * 10 + c - '0'; }
        else if (c == ';') { if (!np) np = 1; if (np < 8) np++; }
        else if (c == '?' || c == '>' || c == '=') prive = 1;
        else if (c >= '@' && c <= '~') { commande(c); etat = 0; curseur(); }
        else if (c == 27) etat = 1;
        return;
    }
    if (etat == 3 || etat == 4) { if (etat == 3) graphique = c == '0'; etat = 0; return; }
    if (c == 27) { etat = 1; return; }
    if (c == '\n') descend();
    else if (c == '\r') cx = 0;
    else if (c == '\b') { if (cx >= COLS) cx = COLS - 2; else if (cx) cx--; else if (cy) cy--, cx = COLS - 1; }
    else if (c == '\t') { do cx++; while (cx < COLS - 1 && !taquets[cx]); if (cx >= COLS) cx = COLS - 1; }
    else if (c >= 32 && c != 127) {
        if (cx >= COLS) cx = 0, descend();               /* le passage a la ligne attend le caractere suivant */
        int e = encre | (gras ? 8 : 0) | (souligne ? 9 : 0), f = fond;
        if (inverse) { int t = e & 7; e = f; f = t; }
        vga[cy * COLS + cx++] = (f << 12) | (e << 8) | (graphique ? trait(c) : c);
    }
    curseur();
}
