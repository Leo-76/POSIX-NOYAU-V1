/* Lit une ligne avec edition ; renvoie une chaine malloc terminee par \n, ou NULL en fin de fichier (Ctrl-D sur ligne vide). */
static char *lit_ligne(const char *prompt)
{
    struct termios ancien, brut;
    if (tcgetattr(0, &ancien) < 0) { fputs(prompt, stdout); fflush(stdout); char *l = NULL; size_t cap = 0; if (getline(&l, &cap, stdin) < 0) { free(l); return NULL; } return l; }
    brut = ancien; brut.c_lflag &= ~(ICANON | ECHO | ISIG); brut.c_iflag &= ~(ICRNL | IXON); brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
    tcsetattr(0, TCSADRAIN, &brut);
    size_t cap = 256, len = 0, pos = 0; char *b = malloc(cap); b[0] = 0;
    int idx = hist_n; char *sauve = NULL; int fin = 0; char *res = NULL;
    fputs(prompt, stdout); fflush(stdout);
    while (!fin) {
        unsigned char c; ssize_t r = read(0, &c, 1);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) { if (!len) { res = NULL; fin = 1; } else { res = strdup(b); fin = 1; } break; }
        if (c == '\r' || c == '\n') { putchar('\n'); res = malloc(len + 2); memcpy(res, b, len); res[len] = '\n'; res[len+1] = 0; fin = 1; }
        else if (c == 4) { if (!len) { putchar('\n'); res = NULL; fin = 1; } }
        else if (c == 3) { fputs("^C\n", stdout); res = strdup("\n"); fin = 1; }
        else if (c == 127 || c == 8) { if (pos) { size_t q = avant(b, pos); efface(b, &len, q, pos); pos = q; redessine(prompt, b, len, pos); } }
        else if (mode_v7 && (c == '#' || c == '@') && pos && b[pos-1] == '\\') { b[pos-1] = (char)c; redessine(prompt, b, len, pos); }
        else if (mode_v7 && c == '#') { if (pos) { size_t q = avant(b, pos); efface(b, &len, q, pos); pos = q; redessine(prompt, b, len, pos); } }
        else if (mode_v7 && c == '@') { len = pos = 0; b[0] = 0; redessine(prompt, b, len, pos); }
        else if (c == '\t') complete(prompt, &b, &cap, &len, &pos);
        else if (c == 23) { size_t q = pos; while (q && b[q-1] == ' ') q--; while (q && b[q-1] != ' ') q--; efface(b, &len, q, pos); pos = q; redessine(prompt, b, len, pos); }
        else if (c == 1) { pos = 0; redessine(prompt, b, len, pos); }
        else if (c == 5) { pos = len; redessine(prompt, b, len, pos); }
        else if (c == 21) { memmove(b, b + pos, len - pos + 1); len -= pos; pos = 0; redessine(prompt, b, len, pos); }
        else if (c == 11) { b[pos] = 0; len = pos; redessine(prompt, b, len, pos); }
        else if (c == 12) { fputs("\033[H\033[2J", stdout); redessine(prompt, b, len, pos); }
        else if (c == 27) {
            unsigned char s1 = 0, s2 = 0;
            if (read(0, &s1, 1) != 1) continue;
            if (s1 != '[' && s1 != 'O') continue;
            if (read(0, &s2, 1) != 1) continue;
            const char *nouv = NULL; int change = 0;
            if (s2 == 'A' && idx > 0) { if (idx == hist_n) { free(sauve); sauve = strdup(b); } idx--; nouv = hist[idx]; change = 1; }
            else if (s2 == 'B' && idx < hist_n) { idx++; nouv = (idx == hist_n) ? (sauve ? sauve : "") : hist[idx]; change = 1; }
            else if (s2 == 'C') { if (pos < len) { pos = apres(b, len, pos); redessine(prompt, b, len, pos); } }
            else if (s2 == 'D') { if (pos) { pos = avant(b, pos); redessine(prompt, b, len, pos); } }
            else if (s2 == 'H') { pos = 0; redessine(prompt, b, len, pos); }
            else if (s2 == 'F') { pos = len; redessine(prompt, b, len, pos); }
            else if (s2 >= '0' && s2 <= '9') { unsigned char t; if (read(0, &t, 1) == 1 && t == '~') {
                if (s2 == '3' && pos < len) { efface(b, &len, pos, apres(b, len, pos)); redessine(prompt, b, len, pos); }
                else if (s2 == '1') { pos = 0; redessine(prompt, b, len, pos); } else if (s2 == '4') { pos = len; redessine(prompt, b, len, pos); } } }
            if (change) { size_t nl = strlen(nouv); if (nl + 2 > cap) { cap = nl + 256; b = realloc(b, cap); } memcpy(b, nouv, nl + 1); len = pos = nl; redessine(prompt, b, len, pos); }
        }
        else if (c >= 32) {
            if (len + 2 > cap) { cap *= 2; b = realloc(b, cap); }
            memmove(b + pos + 1, b + pos, len - pos + 1); b[pos++] = (char)c; len++;
            if (pos == len) { putchar(c); fflush(stdout); } else redessine(prompt, b, len, pos);
        }
    }
    tcsetattr(0, TCSADRAIN, &ancien); free(b); free(sauve);
    return res;
}
