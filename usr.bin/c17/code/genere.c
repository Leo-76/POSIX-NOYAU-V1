static int va_gp, va_fp, va_pile, va_zone;          /* pour la fonction en cours */
/* va_arg : va_list = { gp_offset, fp_offset, zone de debordement, sauvegarde des registres } */
static void argument_variable(Noeud *n)
{
    Type *t = n->type;
    int c[2], nm = classes(t, c), ng = 0, nf = 0;
    for (int i = 0; i < nm; i++) if (c[i] == C_SSE) nf++; else ng++;
    int pile = etiquette_neuve(), fin = etiquette_neuve();
    long copie_ = t->k == K_STRUCT ? reserve_cadre(t->taille > 16 ? 16 : t->taille) : 0;
    genere(n->g);
    o3(0x48, 0x89, 0xC7);                                          /* rdi = va_list */
    if (nm) {
        if (ng) { o2(0x8B, 0x07); o3(0x83, 0xF8, 48 - 8 * ng); saut(0x87, pile); }
        if (nf) { o3(0x8B, 0x47, 0x04); o1(0x3D); d32(176 - 16 * nf); saut(0x87, pile); }
        for (int i = 0; i < nm; i++) {
            int fp = c[i] == C_SSE;
            o3(0x8B, 0x4F, fp ? 4 : 0);                            /* mov ecx,[rdi+position] */
            o4(0x48, 0x8B, 0x47, 0x10); o3(0x48, 0x01, 0xC8);      /* rax = sauvegarde + ecx */
            o4(0x83, 0x47, fp ? 4 : 0, fp ? 16 : 8);
            if (t->k == K_STRUCT) { o3(0x48, 0x8B, 0x00); o3(0x48, 0x89, 0x85); d32(copie_ + 8 * i); }
        }
        if (t->k == K_STRUCT) lea_local(0, copie_);
        saut(0xE9, fin);
    }
    ici(pile);
    o4(0x48, 0x8B, 0x47, 0x08);
    o1(0x48); o3(0x81, 0x47, 0x08); d32(t->k == K_STRUCT ? (t->taille + 7) / 8 * 8 : 8);
    ici(fin);
    charge(t);
}
static void genere(Noeud *n)
{
    switch (n->genre) {
    case N_NUM: immediat(tronque(n->val, n->type)); return;
    case N_TAILLE: o3(0x48, 0x8B, 0x85); d32(n->vt->cache); return;
    case N_VAR: case N_DEREF: case N_LITTERAL: adresse(n); charge(n->type); return;
    case N_MEMBRE: adresse(n); if (champ(n)) charge_champ(n->membre); else charge(n->type); return;
    case N_ADRESSE: adresse(n->g); return;
    case N_AFFECTE: adresse(n->g); pousse(); genere(n->d); if (champ(n->g)) range_champ(n->g->membre); else range(n->type); return;
    case N_COMPOSE: {
        Type *t = n->c->type;
        adresse(n->g); pousse();
        genere(n->d); pousse();
        o1(0x48); o4(0x8B, 0x44, 0x24, 0x08);          /* mov rax,[rsp+8] */
        if (champ(n->g)) charge_champ(n->g->membre); else charge(n->type);
        convertit(n->type, t);
        tire_rdi();
        if (reel(t)) operation_reelle(n->op, t, 0); else operation(n->op, t, t->uns);
        convertit(t, n->type);
        if (champ(n->g)) range_champ(n->g->membre); else range(n->type);
        return;
    }
    case N_POSTINC:
        adresse(n->g); pousse();
        if (champ(n->g)) {          /* ancienne valeur sous l'adresse, puis rangement */
            Membre *m = n->g->membre;
            charge_champ(m); tire_rdi(); pousse(); o1(0x57); profondeur++;          /* push rdi */
            o2(0x48, 0x05); d32(n->val); normalise(n->type);
            range_champ(m); tire_rax();
            return;
        }
        charge(n->type); tire_rdi(); pousse();          /* rdi = adresse, ancienne valeur empilee */
        if (reel(n->type)) {
            vers_xmm(0);
            immediat(bits_reels(n->type, n->val)); vers_xmm(1);
            o4(sse(n->type), 0x0F, 0x58, 0xC1); depuis_xmm0();
        } else { o2(0x48, 0x05); d32(n->val); normalise(n->type); }
        if (n->type->taille == 1) o2(0x88, 0x07); else if (n->type->taille == 2) o3(0x66, 0x89, 0x07);
        else if (n->type->taille == 4) o2(0x89, 0x07); else o3(0x48, 0x89, 0x07);
        tire_rax();
        return;
    case N_NEG:
        genere(n->g);
        if (reel(n->type)) { o4(0x48, 0x0F, 0xBA, 0xF8); o1(n->type->taille == 4 ? 31 : 63); }          /* le bit de signe */
        else { o3(0x48, 0xF7, 0xD8); normalise(n->type); }
        return;
    case N_COMPL: genere(n->g); o3(0x48, 0xF7, 0xD0); normalise(n->type); return;
    case N_NON: genere(n->g); teste(); o3(0x0F, 0x94, 0xC0); o3(0x0F, 0xB6, 0xC0); return;
    case N_ADD: case N_SUB: case N_MUL: case N_DIV: case N_MOD: case N_ET: case N_OU: case N_XOR: case N_DECG: case N_DECD:
    case N_EQ: case N_NE: case N_LT: case N_LE: {
        genere(n->d); pousse(); genere(n->g); tire_rdi();
        Type *t = n->genre >= N_EQ && n->genre <= N_LE ? n->g->type : n->type;
        if (reel(t)) operation_reelle(n->genre, t, (int)n->val); else operation(n->genre, n->type, n->op);
        return;
    }
    case N_CLASSE: classement(n); return;
    case N_ETLOG: case N_OULOG: {
        int court = etiquette_neuve(), fin = etiquette_neuve(), et = n->genre == N_ETLOG;
        genere(n->g); teste(); saut(et ? 0x84 : 0x85, court);
        genere(n->d); teste(); saut(et ? 0x84 : 0x85, court);
        immediat(et); saut(0xE9, fin);
        ici(court); immediat(!et); ici(fin);
        return;
    }
    case N_COND: {
        int sinon = etiquette_neuve(), fin = etiquette_neuve();
        genere(n->c); teste(); saut(0x84, sinon);
        genere(n->g); saut(0xE9, fin);
        ici(sinon); genere(n->d); ici(fin);
        return;
    }
    case N_VIRGULE: genere(n->g); genere(n->d); return;
    case N_CONVERSION: genere(n->g); convertit(n->g->type, n->type); return;
    case N_APPEL: appelle(n); return;
    case N_VA_DEBUT:
        if (!va_zone) ERR_MOT(n->mot, "va_start hors d'une fonction a arguments variables");
        genere(n->g);
        o2(0xC7, 0x00); d32(8 * va_gp);                          /* gp_offset */
        o3(0xC7, 0x40, 0x04); d32(48 + 16 * va_fp);              /* fp_offset */
        o3(0x48, 0x89, 0xC7); lea_local(0, 16 + va_pile); o4(0x48, 0x89, 0x47, 0x08);
        lea_local(0, va_zone); o4(0x48, 0x89, 0x47, 0x10);
        return;
    case N_VA_ARG: argument_variable(n); return;
    case N_VA_COPIE: genere(n->d); pousse(); genere(n->g); o3(0x48, 0x89, 0xC7); tire_rax(); copie_bloc(24); return;
    case N_INIT: {
        Var *v = n->var;
        if (agregat(v->type)) { lea_local(0, v->offset); o3(0x48, 0x89, 0xC7); o2(0x31, 0xC0); o1(0xB9); d32(v->type->taille); o2(0xF3, 0xAA); }
        for (Noeud *i = n->args; i; i = i->suite) {
            lea_local(0, v->offset + (int)i->val); pousse();
            genere(i->g); if (i->membre) range_champ(i->membre); else range(i->type);
        }
        return;
    }
    default: ERR_MOT(n->mot, "expression non compilee");
    }
}
