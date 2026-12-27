/* une ligne de commande ex : sur la derniere ligne de l'ecran dans vi, sur l'entree standard sinon */
static int lit_ligne_ex(char *l, int cap_l, int invite)
{
    int n = 0;
    if (visuel && !ex_mode) {
        for (;;) {
            move(LINES - 1, 0); clrtoeol();
            if (invite) addch(invite);
            for (int i = n > COLS - 3 ? n - (COLS - 3) : 0; i < n; i++) addch((unsigned char)l[i]);
            refresh();
            int c = touche();
            if (c == 27 || c == 3) { interrompu = 0; return -1; }
            if (c == '\n' || c == '\r' || c == KEY_ENTER) break;
            if (c == KEY_BACKSPACE || c == 127 || c == 8) { if (!n) return -1; n--; }
            else if (c == 21) n = 0;
            else { if (c == 22) c = touche(); if (c < 256 && n < cap_l - 1) l[n++] = c; }
        }
        l[n] = 0;
        return n;
    }
    if (invite && !silencieux) { char x = invite; write(1, &x, 1); }
    for (;;) {
        char c;
        ssize_t r = read(0, &c, 1);
        if (r <= 0) { if (r < 0 && errno == EINTR && interrompu) return -1; if (!n) return -1; break; }
        if (c == '\n') break;
        if (n < cap_l - 1) l[n++] = c;
    }
    l[n] = 0;
    return n;
}
