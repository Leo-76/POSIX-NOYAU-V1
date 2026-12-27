int wgetch(WINDOW *w)
{
    if (!E->fini && !w->tampon && (w->marque == NULL || is_wintouched(w))) wrefresh(w);
    else if (!E->fini && !w->tampon && E->voulu) { E->voulu->cy = E->marge + w->by + w->cy; E->voulu->cx = w->bx + w->cx; doupdate(); }
    if (E->n_attente) return E->attente[--E->n_attente];
    int c = octet(w->delai >= 0 ? w->delai : E->demi ? E->demi : -1);
    if (c == ERR) return ERR;
    if (c == 27 && w->keypad) {
        char s[12] = "\033"; int n = 1, d;
        while (n < 11 && (d = octet(w->notimeout ? -1 : 100)) != ERR) {
            s[n++] = d; s[n] = 0;
            int possible = 0;
            for (unsigned i = 0; i < sizeof touches / sizeof *touches; i++) {
                const char *k = cap(touches[i].nom);
                if (!k) continue;
                if (!strcmp(k, s)) return touches[i].code;
                possible |= !strncmp(k, s, n);
            }
            if (!possible) break;
        }
        while (n > 1) ungetch((unsigned char)s[--n]);
    }
    if (w->keypad && (c == 127 || c == 8)) c = KEY_BACKSPACE;
    if (E->echo_mode && c < 256 && (E->du_prog.c_lflag & ICANON) == 0) { waddch(w, c); wrefresh(w); }
    return c;
}
