static void defilement(int c, int n)
{
    int h = LINES - 1, k;
    static int demi;
    if (c == 4 || c == 21) { if (n) demi = n; k = demi ? demi : h / 2; }
    else if (c == 5 || c == 25) k = n ? n : 1;
    else k = (h > 2 ? h - 2 : 1) * (n ? n : 1);
    int bas = c == 4 || c == 5 || c == 6 || c == KEY_NPAGE;
    haut += bas ? k : -k;
    if (haut > nb - 1) haut = nb - 1;
    if (haut < 0) haut = 0;
    saut = 0;
    if (c == 5 || c == 25) { if (lig < haut) lig = haut; if (lig >= haut + h) lig = haut + h - 1; }
    else lig += bas ? k : -k;
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    if (lig < 0) lig = 0;
    col = premier_non_blanc(lig);
}

/* une commande du mode vi */
static void commande(void)
{
    int n = 0, n2 = 0, r = 0, op = 0, c;
    nenr = 0; photo_prise = 0; erreur_cmd = 0;
    int etat_avant = modifie;
    c = touche();
    message[0] = 0;
    for (;;) {
        while (isdigit(c) && (c != '0' || n)) n = n * 10 + c - '0', c = touche();
        if (c != '"') break;
        r = touche(); c = touche();
    }
    if (c && c < 128 && strchr("dcy<>!", c)) {
        op = c; c = touche();
        while (isdigit(c) && (c != '0' || n2)) n2 = n2 * 10 + c - '0', c = touche();
        if (n2) n = (n ? n : 1) * n2;
    }
    if (n > 1000000) n = 1000000;
    int k = n ? n : 1, l2 = lig, c2 = col, genre;
    if (op) {
        if (!nb) { if (op == 'c') { photo(); insertion(1, 0); } goto fin; }
        if (c == op) { l2 = lig + k - 1; if (l2 >= nb) l2 = nb - 1; operateur(op, r, lig, 0, l2, 0, LIGNES_); }
        else if ((genre = mouvement(c, n, op, &l2, &c2))) operateur(op, r, lig, col, l2, c2, genre);
        else if (c != 27) beep();
        goto fin;
    }
    switch (c) {
    case 27: break;
    case 'i': case KEY_IC: photo(); insertion(k, 0); break;
    case 'a': photo(); if (lon(lig)) col++; insertion(k, 0); break;
    case 'I': photo(); col = premier_non_blanc(lig); insertion(k, 0); break;
    case 'A': photo(); col = lon(lig); insertion(k, 0); break;
    case 'R': photo(); insertion(k, 1); break;
    case 'o': case 'O': {
        photo();
        char ind[256] = "";
        if (o_ai && nb) indentation(lig, ind, sizeof ind);
        lig = !nb ? 0 : c == 'o' ? lig + 1 : lig;
        insere_ligne(lig, ind, strlen(ind)); col = lon(lig);
        insertion(k, 0);
        break;
    }
    case 'x': case KEY_DC: if (lon(lig)) operateur('d', r, lig, col, lig, col + k < lon(lig) ? col + k : lon(lig), EXCLUS); break;
    case 'X': if (col) operateur('d', r, lig, col - k > 0 ? col - k : 0, lig, col, EXCLUS); break;
    case 's': photo(); if (nb) operateur('c', r, lig, col, lig, col + k < lon(lig) ? col + k : lon(lig), EXCLUS); else insertion(1, 0); break;
    case 'S': photo(); if (nb) operateur('c', r, lig, 0, lig + k - 1 < nb ? lig + k - 1 : nb - 1, 0, LIGNES_); else insertion(1, 0); break;
    case 'D': case 'C': if (nb) operateur(c == 'D' ? 'd' : 'c', r, lig, col, lig, lon(lig), EXCLUS); break;
    case 'Y': if (nb) operateur('y', r, lig, 0, lig + k - 1 < nb ? lig + k - 1 : nb - 1, 0, LIGNES_); break;
    case 'p': colle(numero_reg(r), 1, k); break;
    case 'P': colle(numero_reg(r), 0, k); break;
    case 'J': { char cmd[64]; if (lig + 1 >= nb) { beep(); break; } int fin = lig + (k < 2 ? 1 : k - 1); if (fin >= nb) fin = nb - 1; int at = lon(lig); snprintf(cmd, sizeof cmd, "%d,%dj", lig + 1, fin + 1); execute_ex(cmd); col = at < lon(lig) ? at : lon(lig) - 1; break; }
    case 'r': {
        int x = touche();
        if (x == 27) break;
        if (col + k > lon(lig)) { beep(); break; }
        photo();
        if (x == '\r' || x == '\n') { supprime(lig, col, lig, col + k); insere_texte(lig, col, "\n", &lig, &col); }
        else { for (int i = 0; i < k; i++) T[lig].s[col + i] = x; col += k - 1; }
        break;
    }
    case '~':
        if (!lon(lig)) break;
        photo();
        while (k-- && col < lon(lig)) {
            unsigned char x = T[lig].s[col];
            T[lig].s[col] = islower(x) ? toupper(x) : tolower(x);
            col++;
        }
        break;
    case 'u': annule(); break;
    case '.': {
        const int *dern = point; int ndern = npoint;
        if (!ndern) { beep(); break; }
        int t[4096], m = 0, i = 0;
        /* un nombre tape avant "." remplace celui de la commande repetee */
        if (n) { if (dern[0] == '"') t[m++] = dern[0], t[m++] = dern[1], i = 2; while (i < ndern && isdigit(dern[i]) && dern[i] != '0') { i++; while (i < ndern && isdigit(dern[i])) i++; }
            char num[16]; int ln = snprintf(num, sizeof num, "%d", n); for (int j = 0; j < ln; j++) t[m++] = num[j]; }
        while (i < ndern && m < 4096) t[m++] = dern[i++];
        nenr = 0;
        pousse(t, m);
        return;
    }
    case '@': {
        int x = touche(), ri = numero_reg(x);
        if (!ri || !reg[ri].t) { beep(); break; }
        int t[4096], m = 0;
        for (const char *s = reg[ri].t; *s && m < 4096; s++) t[m++] = (unsigned char)*s;
        while (k--) pousse(t, m);
        nenr = 0;
        return;
    }
    case 'U': {
        if (lig_u != lig || !ligne_u) { beep(); break; }
        photo();
        char *s = copie(T[lig].s, lon(lig));
        remplace(lig, ligne_u, strlen(ligne_u)); free(ligne_u); ligne_u = s; col = 0;
        break;
    }
    case 'm': {
        int x = touche();
        if (!islower(x) || !nb) break;
        for (int i = 0; i < nb; i++) T[i].marques &= ~(1u << (x - 'a'));
        T[lig].marques |= 1u << (x - 'a'); marque_col[x - 'a'] = col;
        break;
    }
    case 'z': {
        int x = touche(), h = LINES - 1;
        if (n) lig = n - 1 < nb ? n - 1 : nb - 1;
        haut = x == '.' ? lig - h / 2 : x == '-' ? lig - h + 1 : lig;
        if (haut < 0) haut = 0;
        saut = 0;
        break;
    }
    case 4: case 21: case 5: case 25: case 6: case 2: case KEY_NPAGE: case KEY_PPAGE: defilement(c, n); break;
    case 12: clearok(curscr, TRUE); break;
    case 7: execute_ex((char[]){ "file" }); break;
    case ':': {
        char l[512];
        if (lit_ligne_ex(l, sizeof l, ':') < 0) break;
        move(LINES - 1, 0); clrtoeol(); refresh();
        int avant = nb;
        execute_ex(l);
        if (avant != nb && !message[0] && abs(nb - avant) > 4) dit("%d lignes", nb);
        nenr = 0;
        break;
    }
    case 'Z': if (touche() == 'Z') execute_ex((char[]){ "x" }); break;
    case 'Q': endwin(); ex_mode = 1; visuel = 0; break;
    case 3: interrompu = 0; beep(); break;
    default:
        if ((genre = mouvement(c, n, 0, &l2, &c2))) {
            if (strchr("G/?nN%{}()HML'`", c < 128 && c ? c : 1)) prec_l = lig, prec_c = col;
            lig = l2; col = c2;
            if (c == 'j' || c == 'k' || c == KEY_UP || c == KEY_DOWN || c == 14 || c == 16 || c == 10) return;    /* la colonne visee reste */
            voulue = c == '$' || c == KEY_END ? 1000000 : colonne_ecran(lig, col);
            return;
        }
        beep();
    }
fin:
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    if (col >= lon(lig)) col = lon(lig) ? lon(lig) - 1 : 0;
    if (lig < 0) lig = 0;
    voulue = colonne_ecran(lig, col);
    if (modifie != etat_avant && photo_prise && c != 'u' && c != '.' && c != ':') {     /* memoriser pour "." */
        memcpy(point, enregistre, nenr * sizeof *point); npoint = nenr;
    }
}
