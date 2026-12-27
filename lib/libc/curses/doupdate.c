int doupdate(void)
{
    if (!E->voulu) return ERR;
    WINDOW *v_ = E->voulu, *c_ = E->cour;
    if (E->fini) debut_plein_ecran(), c_->clear = 1;
    if (c_->clear) {
        attributs(0); envoie("clear"); E->pos_y = -1;
        for (int y = 0; y < E->lignes; y++) for (int x = 0; x < E->colonnes; x++) c_->l[y][x] = ' ';
        c_->clear = 0;
    }
    for (int y = 0; y < E->lignes; y++) {
        chtype *v = v_->l[y], *c = c_->l[y];
        int fin = E->colonnes, coin = y == E->lignes - 1;
        while (fin > 0 && v[fin - 1] == ' ') fin--;            /* la fin blanche s'efface d'un coup */
        for (int x = 0; x < fin; x++) {
            if (v[x] == c[x] || (coin && x == E->colonnes - 1)) continue;      /* le dernier coin ferait defiler */
            place(y, x); attributs(v[x]);
            emet(glyphe(v[x])); c[x] = v[x];
            if (++E->pos_x >= E->colonnes) E->pos_y = -1;
        }
        int reste = 0;
        for (int x = fin; x < E->colonnes; x++) reste |= c[x] != ' ';
        if (reste) {
            place(y, fin); attributs(0);
            if (cap("el")) { envoie("el"); for (int x = fin; x < E->colonnes; x++) c[x] = ' '; }
            else for (int x = fin; x < E->colonnes - coin; x++) { emet(' '); c[x] = ' '; E->pos_y = -1; }
        }
    }
    attributs(0);
    place(v_->cy, v_->cx);
    vide_sortie();
    return OK;
}
