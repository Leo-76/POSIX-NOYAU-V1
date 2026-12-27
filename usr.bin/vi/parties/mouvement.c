static int dern_f, dern_fc, dern_sens = 1;
static int dans_la_ligne(int cmd, int x, int n, int *c)
{
    int sens = cmd == 'f' || cmd == 't' ? 1 : -1, i = *c;
    if ((cmd == 't' || cmd == 'T') && car(lig, i + sens) == x) i += sens;
    for (; n; n--) {
        do i += sens; while (i >= 0 && i < lon(lig) && car(lig, i) != x);
        if (i < 0 || i >= lon(lig)) return 0;
    }
    *c = cmd == 't' ? i - 1 : cmd == 'T' ? i + 1 : i;
    return 1;
}
enum { EXCLUS = 1, INCLUS, LIGNES_ };
/* applique le mouvement "m" repete n fois (0 : pas de nombre) ; rend son genre, ou 0 */
static int mouvement(int m, int n, int op, int *pl, int *pc)
{
    int l = lig, c = col, k = n ? n : 1, genre = EXCLUS;
    switch (m) {
    case 'h': case KEY_LEFT: case 8: case KEY_BACKSPACE: case 127: if (!c) return 0; c = c > k ? c - k : 0; break;
    case 'l': case ' ': case KEY_RIGHT: if (c >= lon(l) - (op ? 0 : 1)) return 0; c += k; if (c > lon(l) - (op ? 0 : 1)) c = lon(l) - (op ? 0 : 1); break;
    case 'j': case 'k': case KEY_UP: case KEY_DOWN: case 10: case 14: case 16: {
        int d = m == 'k' || m == KEY_UP || m == 16 ? -k : k;
        if ((d < 0 && !l) || (d > 0 && l >= nb - 1)) return 0;
        l += d; if (l < 0) l = 0; if (l >= nb) l = nb - 1;
        c = voulue >= 1000000 ? lon(l) - 1 : octet_a_la_colonne(l, voulue);
        if (c >= lon(l)) c = lon(l) ? lon(l) - 1 : 0;
        genre = LIGNES_; break;
    }
    case '\r': case '+': case KEY_ENTER: case '-': case '_': {
        int d = m == '-' ? -k : m == '_' ? k - 1 : k;
        if (l + d < 0 || l + d >= nb) return 0;
        l += d; c = premier_non_blanc(l); genre = LIGNES_; break;
    }
    case '0': case KEY_HOME: c = 0; break;
    case '^': c = premier_non_blanc(l); break;
    case '$': case KEY_END: l += k - 1; if (l >= nb) return 0; c = lon(l) ? lon(l) - 1 : 0; genre = INCLUS; break;
    case '|': c = octet_a_la_colonne(l, k - 1); if (c >= lon(l)) c = lon(l) ? lon(l) - 1 : 0; break;
    case 'G': l = n ? n - 1 : nb - 1; if (l < 0 || l >= nb) return 0; c = premier_non_blanc(l); genre = LIGNES_; break;
    case 'w': case 'W': {
        int gros = m == 'W';
        if (op == 'c' && classe(car(l, c), gros)) {     /* "cw" s'arrete a la fin du mot */
            int cl = classe(car(l, c), gros);
            while (classe(car(l, c + 1), gros) == cl) c++;
            for (int i = 1; i < k; i++) fin_de_mot(&l, &c, gros);
            genre = INCLUS; break;
        }
        for (int i = 0; i < k; i++) {
            int al = l, ac = c;
            mot_suivant(&l, &c, gros);
            if (op && i == k - 1 && l > al) l = al, c = lon(al), (void)ac;     /* un operateur ne franchit pas la fin de ligne */
        }
        break;
    }
    case 'b': case 'B': while (k--) mot_precedent(&l, &c, m == 'B'); break;
    case 'e': case 'E': while (k--) fin_de_mot(&l, &c, m == 'E'); genre = INCLUS; break;
    case 'f': case 'F': case 't': case 'T': {
        int x = touche();
        if (x == 27) return 0;
        dern_f = m; dern_fc = x;
        if (!dans_la_ligne(m, x, k, &c)) return 0;
        genre = m == 'f' || m == 't' ? INCLUS : EXCLUS; break;
    }
    case ';': case ',': {
        int cmd = dern_f;
        if (!cmd) return 0;
        if (m == ',') cmd = cmd == 'f' ? 'F' : cmd == 'F' ? 'f' : cmd == 't' ? 'T' : 't';
        if (!dans_la_ligne(cmd, dern_fc, k, &c)) return 0;
        genre = cmd == 'f' || cmd == 't' ? INCLUS : EXCLUS; break;
    }
    case '%': if (!paire(&l, &c)) return 0; genre = INCLUS; break;
    case '{': case '}': {
        int d = m == '}' ? 1 : -1;
        while (k--) {
            while (l + d >= 0 && l + d < nb && ligne_vide(l)) l += d;
            do l += d; while (l > 0 && l < nb - 1 && !ligne_vide(l));
            if (l <= 0) { l = 0; break; }
            if (l >= nb - 1) { l = nb - 1; break; }
        }
        c = d > 0 && l == nb - 1 && !ligne_vide(l) ? (lon(l) ? lon(l) - (op ? 0 : 1) : 0) : 0;
        break;
    }
    case ')': case '(':
        while (k--) do { if (!(m == ')' ? avance(&l, &c) : recule(&l, &c))) break; } while (!debut_phrase(l, c));
        break;
    case 'H': case 'M': case 'L': {
        int y = -saut, der = haut;
        while (der < nb - 1 && y + rangees(der) + rangees(der + 1) <= LINES - 1) y += rangees(der++);
        l = m == 'H' ? haut + k - 1 : m == 'L' ? der - k + 1 : (haut + der) / 2;
        if (l < haut) l = haut; if (l > der) l = der;
        c = premier_non_blanc(l); genre = LIGNES_; break;
    }
    case '\'': case '`': {
        int x = touche(), trouve = -1, cc = 0;
        if (x == '\'' || x == '`') {
            if (prec_l < 0 || prec_l >= nb) return 0;
            trouve = prec_l; cc = prec_c;
        } else {
            if (!islower(x)) return 0;
            for (int i = 0; i < nb; i++) if (T[i].marques & (1u << (x - 'a'))) trouve = i;
            if (trouve < 0) { refus("marque absente"); return 0; }
            cc = marque_col[x - 'a'];
        }
        l = trouve;
        if (m == '\'') c = premier_non_blanc(l), genre = LIGNES_;
        else c = cc < lon(l) ? cc : lon(l) ? lon(l) - 1 : 0;
        break;
    }
    case '/': case '?': case 'n': case 'N': {
        static int sens_recherche = 1;
        char motif[256] = "";
        int s;
        if (m == '/' || m == '?') {
            if (lit_ligne_ex(motif, sizeof motif, m) < 0) return 0;
            s = sens_recherche = m == '/' ? 1 : -1;
            if (*motif && motif[strlen(motif) - 1] == m && (strlen(motif) < 2 || motif[strlen(motif) - 2] != '\\')) motif[strlen(motif) - 1] = 0;
        } else s = m == 'n' ? sens_recherche : -sens_recherche;
        while (k--) if (!cherche(motif, &l, &c, s)) return 0;
        break;
    }
    default: return 0;
    }
    *pl = l; *pc = c;
    return genre;
}
