/* ---------- fonctions et unite de traduction ---------- */
/* les declarations qui suivent f(a, b) ; rend le type de la definition, avec les parametres tels qu'ils
   arrivent (promus, ou ceux d'un prototype deja vu) ; declares recoit les types ecrits */
static Type *parametres_anciens(Type *t, Type *prototype, Type **declares)
{
    Type *d = zalloc(sizeof *d);
    *d = *t; d->nparams = t->nanciens; d->variadique = 0;
    d->params = zalloc(64 * sizeof *d->params);
    while (!est(mot, "{")) {
        int stockage = 0;
        if (!est_type(mot)) ERR_MOT(mot, "declaration de parametre attendue avant « %s »", mot->t);
        Type *base = specificateurs(&stockage);
        do {
            char *nom = NULL;
            Type *pt = declarateur(base, &nom);
            accepte_attributs(NULL);
            int i = 0;
            while (nom && i < t->nanciens && strcmp(t->noms[i], nom)) i++;
            if (!nom || i == t->nanciens) ERR_MOT(mot, "%s n'est pas un parametre", nom ? nom : "?");
            if (declares[i]) ERR_MOT(mot, "parametre declare deux fois : %s", nom);
            declares[i] = ajuste_parametre(pt);
        } while (accepte(","));
        exige(";");
    }
    if (prototype && prototype->nparams != t->nanciens) ERR_MOT(mot, "le prototype n'a pas le meme nombre de parametres");
    for (int i = 0; i < t->nanciens; i++) {
        if (!declares[i]) declares[i] = &t_int;
        d->params[i] = prototype ? prototype->params[i] : promu_argument(nu(declares[i]));
    }
    return d;
}
static void fonction(Var *v, char *nom, Type *t, int statique)
{
    fonction_courante = v; nom_fonction = nom;
    cadre = 0; marques = NULL; fonction_vla = 0; va_zone = 0; va_gp = va_fp = va_pile = 0;
    Var *params[64];
    Type *declares[64] = { 0 };
    if (t->nanciens) t = parametres_anciens(t, v->type->k == K_FONCTION && !v->type->ancien ? v->type : NULL, declares);
    Place place[64];
    Compte k = { 0, 0, 0 };
    pointeur_resultat = 0;
    if (t->base->k == K_STRUCT && t->base->taille > 16) { cadre += 8; pointeur_resultat = -cadre; k.gp = 1; }
    pas_long_double(t->base, mot);
    entre();
    for (int i = 0; i < t->nparams; i++) {
        Type *pt = t->params[i];
        if (!t->noms[i]) ERR_MOT(mot, "parametre sans nom");
        pas_long_double(pt, mot);
        if (pt->k == K_STRUCT && !pt->complet) ERR_MOT(mot, "parametre de type incomplet");
        if (t->vars && t->vars[i]) {
            params[i] = t->vars[i]; params[i]->local = 1;
            params[i]->s = portee->vars; portee->vars = params[i];
        } else params[i] = variable_locale(t->noms[i], declares[i] ? declares[i] : pt);
        long ou = 0;
        place[i] = place_argument(pt, &k, &ou);
        if (!place[i].n) params[i]->offset = 16 + ou;
        else { cadre += pt->k == K_STRUCT ? (pt->taille + 7) / 8 * 8 : 8; params[i]->offset = -cadre; }
    }
    if (t->variadique && !t->ancien) {
        cadre += 176; va_zone = -cadre;          /* 6 registres generaux puis 8 registres xmm */
        va_gp = k.gp; va_fp = k.fp;
        va_pile = k.pile;
    }
    Noeud tailles = { 0 }, *ft = &tailles;
    for (int i = 0; i < t->nparams; i++) ft = instancie(params[i]->type, ft);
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
    for (int i = 0; i < t->nparams; i++) for (int j = 0; j < place[i].n; j++) {
        int r = place[i].r[j];
        if (r >= 8) { o3(0x66, 0x0F, 0xD6); o1(0x85 | (r - 8) << 3); }          /* movq [rbp+d],xmm */
        else o3(reg_[r][0], 0x89, reg_[r][1]);
        d32(params[i]->offset + 8 * j);
    }
    for (int i = 0; i < t->nparams; i++)          /* a l'ancienne : un float est arrive en double */
        if (declares[i] && reel(declares[i]) && declares[i]->taille == 4 && t->params[i]->taille == 8) {
            o4(0xF2, 0x0F, 0x10, 0x85); d32(params[i]->offset);
            o4(0xF2, 0x0F, 0x5A, 0xC0);
            o4(0xF3, 0x0F, 0x11, 0x85); d32(params[i]->offset);
        }
    if (va_zone) {
        for (int i = 0; i < 6; i++) { o3(reg_[i][0], 0x89, reg_[i][1]); d32(va_zone + 8 * i); }
        for (int i = 0; i < 8; i++) { o3(0x66, 0x0F, 0xD6); o1(0x85 | i << 3); d32(va_zone + 48 + 16 * i); }
    }
    lbl_retour = etiquette_neuve();
    profondeur = 0;
    if (fonction_vla) {
        cadre += 8; sp_courant = -cadre;
        o3(0x48, 0x89, 0xA5); d32(sp_courant);
    }
    for (Noeud *i = tailles.suite; i; i = i->suite) execute(i);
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
