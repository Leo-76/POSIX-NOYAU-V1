/* ---------- fonctions et unite de traduction ---------- */
static void fonction(Var *v, char *nom, Type *t, int statique)
{
    fonction_courante = v; nom_fonction = nom;
    cadre = 0; marques = NULL; va_zone = 0; va_gp = va_pile = 0;
    Var *params[64];
    int reg = 0, premier[64];
    long pile = 0;
    pointeur_resultat = 0;
    if (t->base->k == K_STRUCT && t->base->taille > 16) { cadre += 8; pointeur_resultat = -cadre; reg = 1; }
    entre();
    for (int i = 0; i < t->nparams; i++) {
        Type *pt = t->params[i];
        if (!t->noms[i]) ERR_MOT(mot, "parametre sans nom");
        if (pt->k == K_FLOTTANT) ERR_MOT(mot, "les nombres a virgule ne sont pas compiles par c17");
        if (pt->k == K_STRUCT && !pt->complet) ERR_MOT(mot, "parametre de type incomplet");
        params[i] = variable_locale(t->noms[i], pt);
        long ou = 0;
        premier[i] = place_argument(pt, &reg, &pile, &ou);
        if (premier[i] < 0) params[i]->offset = 16 + ou;
        else { cadre += pt->k == K_STRUCT ? (pt->taille + 7) / 8 * 8 : 8; params[i]->offset = -cadre; }
    }
    if (t->variadique && !t->ancien) {
        cadre += 48; va_zone = -cadre;
        va_gp = reg;
        va_pile = pile;
    }
    exige("{");
    Noeud *corps = bloc();
    sort();
    for (struct marque *m = marques; m; m = m->s) if (!m->posee) ERR_MOT(mot, "etiquette absente : %s", m->nom);

    aligne(&sec[SEC_CODE], 16);
    long debut = sec[SEC_CODE].n;
    o1(0x55); o3(0x48, 0x89, 0xE5);
    o3(0x48, 0x81, 0xEC); long taille_cadre = sec[SEC_CODE].n; d32(0);
    static const unsigned char reg_[6][2] = { { 0x48, 0xBD }, { 0x48, 0xB5 }, { 0x48, 0x95 }, { 0x48, 0x8D }, { 0x4C, 0x85 }, { 0x4C, 0x8D } };
    if (pointeur_resultat) { o3(reg_[0][0], 0x89, reg_[0][1]); d32(pointeur_resultat); }
    for (int i = 0; i < t->nparams; i++) {
        if (premier[i] < 0) continue;
        o3(reg_[premier[i]][0], 0x89, reg_[premier[i]][1]); d32(params[i]->offset);
        if (t->params[i]->k == K_STRUCT && t->params[i]->taille > 8) { o3(reg_[premier[i] + 1][0], 0x89, reg_[premier[i] + 1][1]); d32(params[i]->offset + 8); }
    }
    if (va_zone) for (int i = 0; i < 6; i++) { o3(reg_[i][0], 0x89, reg_[i][1]); d32(va_zone + 8 * i); }
    lbl_retour = etiquette_neuve();
    profondeur = 0;
    execute(corps);
    if (!strcmp(nom, "main")) o2(0x31, 0xC0);
    ici(lbl_retour);
    o2(0xC9, 0xC3);
    resout_sauts();
    int reserve = (cadre + 15) & ~15;
    memcpy(sec[SEC_CODE].p + taille_cadre, &reserve, 4);
    Symbole *s = &syms[symbole_de(v)];
    if (s->sec != SEC_AUCUNE) ERR_MOT(mot, "redefinition de %s", nom);
    s->sec = SEC_CODE; s->valeur = debut; s->taille = sec[SEC_CODE].n - debut; s->global = !statique;
    nom_fonction = "";
}
