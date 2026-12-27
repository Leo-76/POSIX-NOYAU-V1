static void colle(int r, int apres, int k)
{
    if (!reg[r].t) { refus("registre vide"); return; }
    photo();
    if (reg[r].lignes) {
        int a = nb ? lig + apres : 0, premiere = a;
        while (k--) { const char *t = reg[r].t; while (*t) { const char *f = strchr(t, '\n'); int n = f ? (int)(f - t) : (int)strlen(t); insere_ligne(a++, t, n); t += n + (f != 0); } }
        lig = premiere; col = premier_non_blanc(lig);
    } else {
        if (!nb) insere_ligne(0, "", 0);
        int c = col + (apres && lon(lig) ? 1 : 0), l = lig, fl = lig, fc = c;
        while (k--) insere_texte(fl, fc, reg[r].t, &fl, &fc);
        if (strchr(reg[r].t, '\n')) lig = l, col = c;
        else lig = fl, col = fc ? fc - 1 : 0;
    }
}
static void operateur(int op, int r, int l1, int c1, int l2, int c2, int genre)
{
    if (l2 < l1 || (l2 == l1 && c2 < c1)) { int t = l1; l1 = l2; l2 = t; t = c1; c1 = c2; c2 = t; }
    if (op == '>' || op == '<' || op == '!') {
        if (op == '!') {
            char l[256];
            if (lit_ligne_ex(l, sizeof l, '!') < 0 || !*l) return;
            snprintf(dernier_filtre, sizeof dernier_filtre, "%s", l);
            filtre(l1, l2, l);
        } else {
            char cmd[64];
            snprintf(cmd, sizeof cmd, "%d,%d%c", l1 + 1, l2 + 1, op);
            execute_ex(cmd);
        }
        lig = l1; col = premier_non_blanc(lig);
        return;
    }
    if (genre == INCLUS) c2 = c2 < lon(l2) ? c2 + 1 : c2;
    /* un mouvement exclusif qui finit en colonne 0 s'arrete a la fin de la ligne precedente */
    if (genre == EXCLUS && l2 > l1 && !c2) { l2--; c2 = lon(l2); if (c1 <= premier_non_blanc(l1)) genre = LIGNES_; }
    if (genre == LIGNES_) {
        if (op == 'y') { range(r, texte_lignes(l1, l2), 1); if (l1 < lig) lig = l1; if (l2 - l1 > 4) dit("%d lignes copiees", l2 - l1 + 1); return; }
        photo();
        range_retrait(r, texte_lignes(l1, l2), 1);
        if (op == 'c') {
            char ind[256] = "";
            if (o_ai) indentation(l1, ind, sizeof ind);
            retire_lignes(l1, l2 - l1 + 1);
            insere_ligne(l1, ind, strlen(ind)); lig = l1; col = lon(lig);
            insertion(1, 0);
        } else {
            retire_lignes(l1, l2 - l1 + 1);
            lig = l1 < nb ? l1 : nb ? nb - 1 : 0; col = premier_non_blanc(lig);
        }
        return;
    }
    if (op == 'y') { range(r, extrait(l1, c1, l2, c2), 0); lig = l1; col = c1; return; }
    photo();
    range_retrait(r, extrait(l1, c1, l2, c2), 0);
    supprime(l1, c1, l2, c2);
    lig = l1; col = c1;
    if (op == 'c') insertion(1, 0);
}
