int wgetnstr(WINDOW *w, char *s, int max)
{
    int n = 0, e = E->echo_mode, k = w->keypad;
    E->echo_mode = 0; w->keypad = 1;
    struct termios avant = E->du_prog;
    E->du_prog.c_lflag &= ~ICANON; E->du_prog.c_cc[VMIN] = 1; E->du_prog.c_cc[VTIME] = 0; mode();
    int c, efface = E->du_shell.c_cc[VERASE], tue = E->du_shell.c_cc[VKILL];
    while ((c = wgetch(w)) != ERR && c != '\n' && c != '\r' && c != KEY_ENTER) {
        if (c == KEY_BACKSPACE || c == efface || c == KEY_LEFT) { if (n) { n--; if (e && w->cx) w->cx--, wdelch(w); } }
        else if (c == tue) { while (n) { n--; if (e && w->cx) w->cx--, wdelch(w); } }
        else if (c < 256 && (max < 0 || n < max)) { s[n++] = c; if (e) waddch(w, c); }
    }
    s[n] = 0;
    E->du_prog = avant; mode(); E->echo_mode = e; w->keypad = k;
    return c == ERR ? ERR : OK;
}
