/* Ctrl-R : recherche incrementale en remontant l'historique. La ligne trouvee est placee dans l ;
   rend 1 s'il faut l'executer, 0 pour continuer a l'editer. */
static int recherche(char *l, int *n, int cap)
{
    char q[64] = ""; int nq = 0, trouve = -1, depart = nhist - 1, large = 0;
    for (;;) {
        trouve = -1;
        for (int i = depart; nq && i >= 0; i--) if (strstr(hist[i], q)) { trouve = i; break; }
        char t[1200];
        int lt = snprintf(t, sizeof t, "(recherche)`%s': %s", q, trouve >= 0 ? hist[trouve] : "");
        if (lt > (int)sizeof t - 1) lt = sizeof t - 1;
        write(1, "\r", 1); write(1, t, lt);
        for (int i = lt; i < large; i++) write(1, " ", 1);
        for (int i = lt; i < large; i++) write(1, "\b", 1);
        large = lt;
        unsigned char c;
        if (read(0, &c, 1) != 1) c = 7;
        if (c == 18) { if (trouve > 0) depart = trouve - 1; continue; }
        if (c == 127 || c == 8) { if (nq) q[--nq] = 0; depart = nhist - 1; continue; }
        if (c >= 32 && nq < (int)sizeof q - 1) { q[nq++] = c; q[nq] = 0; if (trouve >= 0) depart = trouve; continue; }
        int annule = c == 7 || c == 3;
        if (!annule && trouve >= 0) { *n = strlen(hist[trouve]); if (*n > cap - 1) *n = cap - 1; memcpy(l, hist[trouve], *n); }
        write(1, "\r", 1);
        for (int i = 0; i < large; i++) write(1, " ", 1);
        write(1, "\r", 1);
        if (c == 27) { unsigned char x; read(0, &x, 1); if (x == '[') read(0, &x, 1); }   /* fleche : on garde la ligne */
        return !annule && (c == '\n' || c == '\r');
    }
}
