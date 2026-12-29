/* 0 : fin de fichier ; -2 : interrompue */
static int edite(char *l, int cap)
{
    struct termios avant, brut;
    if (tcgetattr(0, &avant)) return 0;
    brut = avant; brut.c_lflag &= ~(ICANON | ECHO); brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
    tcsetattr(0, TCSADRAIN, &brut);
    printf("%s", invite_courante);
    int n = 0, pos = 0, affiche = 0, ou = 0, h = nhist, res = 1;
    for (;;) {
        unsigned char c;
        ssize_t r = read(0, &c, 1);
        if (r < 0 && errno == EINTR) { if (recu[SIGINT]) { res = -2; break; }
            if (opt_b && recu[SIGCHLD]) {          /* set -b : annoncer la fin d'un travail tout de suite */
                write(1, "\n", 1); ramasse();
                printf("%s", invite_courante); affiche = ou = 0; redessine(l, n, pos, &affiche, &ou);
            }
            continue;
        }
        if (r != 1) { res = 0; break; }
        if (c == '\n' || c == '\r') break;
        if (c == 4) { if (!n) { res = 0; break; } if (pos < n) { memmove(l + pos, l + pos + 1, n - pos - 1); n--; } }
        else if (c == 127 || c == 8 || (c && c == avant.c_cc[VERASE])) { if (pos) { memmove(l + pos - 1, l + pos, n - pos); pos--; n--; } }
        else if (c && c == avant.c_cc[VKILL]) { n = pos = 0; }
        else if (c == 11) { n = pos; }
        else if (c == 1) pos = 0;
        else if (c == 5) pos = n;
        else if (c == 9) { redessine(l, n, pos, &affiche, &ou); complete(l, &n, &pos, cap - 1); }
        else if (c == 18) {
            int lance_ = recherche(l, &n, cap);
            pos = n; affiche = ou = 0;
            printf("%s", invite_courante);
            if (lance_) { write(1, l, n); ou = n; break; }
        }
        else if (c == 27) {
            unsigned char a, b;
            if (read(0, &a, 1) != 1 || a != '[' || read(0, &b, 1) != 1) continue;
            if (b == 'D') { if (pos) pos--; }
            else if (b == 'C') { if (pos < n) pos++; }
            else if (b == 'A' || b == 'B') {
                if (b == 'A' && h > 0) h--; else if (b == 'B' && h < nhist) h++; else continue;
                n = 0;
                if (h < nhist) { n = strlen(hist[h]); if (n > cap - 1) n = cap - 1; memcpy(l, hist[h], n); }
                pos = n;
            }
        } else if (c >= 32 && n < cap - 1) {
            memmove(l + pos + 1, l + pos, n - pos);
            l[pos++] = c; n++;
            if (pos == n) { write(1, &c, 1); affiche = n; ou = pos; continue; }
        }
        redessine(l, n, pos, &affiche, &ou);
    }
    if (res == 1) write(1, l + ou, n - ou);
    write(1, "\n", 1);
    tcsetattr(0, TCSADRAIN, &avant);
    l[n] = 0;
    return res;
}
