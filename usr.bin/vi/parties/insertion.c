/* ---------- saisie dans vi ---------- */
static char *dernier_insere;
static int indentation(int l, char *d, int cap_d)
{
    int n = 0;
    while (n < cap_d - 1 && (T[l].s[n] == ' ' || T[l].s[n] == '\t')) d[n] = T[l].s[n], n++;
    d[n] = 0;
    return n;
}
/* mode insertion (ou remplacement) a la position courante, repete "fois" fois */
static void insertion(int fois, int remplacement)
{
    static char saisi[8192], efface[8192];
    int n = 0, l0 = lig, c0 = col, auto_n = 0, ne = 0;
    if (!nb) insere_ligne(0, "", 0);
    char ind[256];
    mode_affiche = remplacement ? "-- REMPLACE --" : "-- INSERTION --";
    message[0] = 0;
    for (;;) {
        affiche();
        int c = touche();
        if (c == 27 || c == 3) { interrompu = 0; break; }
        if (c == KEY_LEFT || c == KEY_RIGHT || c == KEY_UP || c == KEY_DOWN) {   /* les fleches commencent une nouvelle insertion */
            if (c == KEY_LEFT && col) col--; else if (c == KEY_RIGHT && col < lon(lig)) col++;
            else if (c == KEY_UP && lig) lig--; else if (c == KEY_DOWN && lig < nb - 1) lig++;
            if (col > lon(lig)) col = lon(lig);
            l0 = lig; c0 = col; n = 0; auto_n = 0; fois = 1;
            continue;
        }
        if (c == KEY_BACKSPACE || c == 127 || c == 8 || c == 23 || c == 21) {
            int cible;
            if (lig == l0) cible = c == 21 ? (col >= c0 ? c0 : 0) : -1;
            else cible = c == 21 ? 0 : -1;
            if (c == 23) { cible = col; while (cible && T[lig].s[cible - 1] == ' ') cible--; if (cible) { int m = isalnum((unsigned char)T[lig].s[cible - 1]); while (cible && T[lig].s[cible - 1] != ' ' && !!isalnum((unsigned char)T[lig].s[cible - 1]) == m) cible--; } if (lig == l0 && col > c0 && cible < c0) cible = c0; }
            else if (c != 21) cible = col - 1;
            if (col == 0) {
                if (lig > l0 && !remplacement) { col = lon(lig - 1); supprime(lig - 1, col, lig, 0); lig--; if (n) n--; }
                continue;
            }
            while (col > cible && col > 0) {
                if (remplacement && ne && lig == l0 && col > c0) { char x = efface[--ne]; col--; if (x) T[lig].s[col] = x; else supprime(lig, col, lig, col + 1); }
                else if (remplacement) col--;
                else supprime(lig, col - 1, lig, col), col--;
                if (n) n--;
            }
            if (lig == l0 && col < c0) c0 = col;
            continue;
        }
        if (c == 4 || c == 20) {                /* reculer ou avancer le retrait */
            int k = 0, x = 0;
            while (T[lig].s[k] == ' ' || T[lig].s[k] == '\t') x += largeur_de((unsigned char)T[lig].s[k], x), k++;
            x += c == 20 ? o_sw : -((x % o_sw) ? x % o_sw : o_sw);
            if (x < 0) x = 0;
            int j = 0; while (x >= o_ts && j < 200) ind[j++] = '\t', x -= o_ts; while (x-- > 0 && j < 250) ind[j++] = ' '; ind[j] = 0;
            int reste = col - k;
            supprime(lig, 0, lig, k); insere_texte(lig, 0, ind, NULL, NULL);
            col = j + (reste > 0 ? reste : 0);
            auto_n = 0;
            continue;
        }
        if (c == 22) { c = touche(); }
        else if (c == '\r' || c == KEY_ENTER) c = '\n';
        if (c > 255) continue;
        if (c == '\n') {
            int k = 0;
            if (o_ai) {
                k = indentation(lig, ind, sizeof ind);
                if (k > col) k = col, ind[k] = 0;
                if (auto_n && col == auto_n && lon(lig) == auto_n) remplace(lig, "", 0), col = 0;     /* ligne restee vide */
            }
            insere_texte(lig, col, "\n", &lig, &col);
            if (n < 8191) saisi[n++] = '\n';
            if (o_ai) {
                int z = 0; while (T[lig].s[z] == ' ' || T[lig].s[z] == '\t') z++;
                supprime(lig, 0, lig, z); insere_texte(lig, 0, ind, NULL, NULL);
                col = auto_n = k;
            }
            continue;
        }
        char t[2] = { (char)c, 0 };
        if (!c) continue;
        if (remplacement) {
            if (ne < 8191) efface[ne++] = col < lon(lig) ? T[lig].s[col] : 0;
            if (col < lon(lig)) T[lig].s[col] = c; else insere_texte(lig, col, t, NULL, NULL);
            col++;
        } else insere_texte(lig, col, t, &lig, &col);
        if (n < 8191) saisi[n++] = c;
    }
    saisi[n] = 0;
    if (auto_n && col == auto_n && lon(lig) == auto_n) remplace(lig, "", 0), col = 0;
    while (--fois > 0 && n) {
        if (remplacement) for (int i = 0; i < n; i++) { if (col < lon(lig)) supprime(lig, col, lig, col + 1); char t[2] = { saisi[i], 0 }; insere_texte(lig, col, t, &lig, &col); }
        else insere_texte(lig, col, saisi, &lig, &col);
    }
    free(dernier_insere); dernier_insere = copie(saisi, n);
    if (col) col--;
    mode_affiche = "";
}
