static int va_gp, va_fp, va_pile, va_zone;          /* pour la fonction en cours */
/* va_arg : va_list = { gp_offset, fp_offset, zone de debordement, sauvegarde des registres } */
static void argument_variable(Noeud *n)
{
    Type *t = n->type;
    int c[2], nm = classes(t, c), ng = 0, nf = 0;
    long pas = par_adresse(t) ? (t->taille + 7) / 8 * 8 : 8;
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
    if (t->align >= 16) {
        o4(0x48, 0x83, 0xC0, 0x0F); o4(0x48, 0x83, 0xE0, 0xF0);          /* aligne a 16 */
        o3(0x48, 0x8D, 0x88); d32(pas); o4(0x48, 0x89, 0x4F, 0x08);
    } else { o1(0x48); o3(0x81, 0x47, 0x08); d32(pas); }
    ici(fin);
    charge(t);
}
/* xchg [rdi] avec rax (modrm 07) ou rcx (0F) */
static void echange(int taille, int modrm)
{
    int m = modrm == 0x07 ? 0x07 : 0x0F;
    if (taille == 1) o2(0x86, m); else if (taille == 2) o3(0x66, 0x87, m); else if (taille == 4) o2(0x87, m); else o3(0x48, 0x87, m);
}
static void echange_si_egal(int taille)          /* lock cmpxchg [rdi],rdx ; compare avec rax */
{
    o1(0xF0);
    if (taille == 2) o1(0x66);
    if (taille == 8) o1(0x48);
    o3(0x0F, taille == 1 ? 0xB0 : 0xB1, 0x17);
}
/* objet op= operande, recommence tant qu'un autre fil a change l'objet entre la lecture et l'ecriture */
static void boucle_atomique(Noeud *objet, Noeud *operande, int op, Type *t, int rend_ancien)
{
    Type *type = objet->type;
    int reprise = etiquette_neuve();
    adresse(objet); pousse();
    genere(operande); pousse();
    ici(reprise);
    o1(0x48); o4(0x8B, 0x44, 0x24, 0x08);              /* mov rax,[rsp+8] */
    charge(type); pousse();                            /* la valeur lue */
    convertit(type, t);
    o1(0x48); o4(0x8B, 0x7C, 0x24, 0x08);              /* mov rdi,[rsp+8] : l'operande */
    if (reel(t)) operation_reelle(op, t, 0); else operation(op, t, t->uns);
    convertit(t, type);
    o3(0x48, 0x89, 0xC2);                              /* rdx = nouvelle valeur */
    tire_rax();
    o1(0x48); o4(0x8B, 0x7C, 0x24, 0x08);              /* mov rdi,[rsp+8] : l'objet */
    echange_si_egal(type->taille);
    saut(0x85, reprise);
    if (!rend_ancien) o3(0x48, 0x89, 0xD0);
    o4(0x48, 0x83, 0xC4, 0x10); profondeur -= 2;
}
static void genere(Noeud *n)
{
    switch (n->genre) {
    case N_NUM:
        if (etendu(n->type)) {          /* la constante est rangee avec les donnees en lecture seule */
            char octets_[16] = { 0 };
            memcpy(octets_, &n->ld, 10);
            aligne(&sec[SEC_RO], 16);
            Var *v = chaine_anonyme(octets_, 16);
            o3(0x48, 0x8D, 0x05); relocation(SEC_CODE, sec[SEC_CODE].n, R_PC32, v->sym, -4); d32(0);
        } else immediat(tronque(n->val, n->type));
        return;
    case N_TAILLE: o3(0x48, 0x8B, 0x85); d32(n->vt->cache); return;
    case N_VAR: case N_DEREF: case N_LITTERAL: adresse(n); charge(n->type); return;
    case N_MEMBRE: adresse(n); if (champ(n)) charge_champ(n->membre); else charge(n->type); return;
    case N_ADRESSE: adresse(n->g); return;
    case N_AFFECTE:
        adresse(n->g); pousse(); genere(n->d);
        if (champ(n->g)) range_champ(n->g->membre);
        else if (n->g->type->qual & Q_ATOMIC) {          /* xchg d'une copie : rax garde la valeur */
            tire_rdi(); o3(0x48, 0x89, 0xC1); echange(n->g->type->taille, 0x0F);
        } else range(n->type);
        return;
    case N_ECHANGE: adresse(n->g); pousse(); genere(n->d); tire_rdi(); echange(n->g->type->taille, 0x07); normalise(n->type); return;
    case N_BARRIERE: if (n->val) o3(0x0F, 0xAE, 0xF0); return;          /* mfence */
    case N_CAS_ATOMIQUE: {
        int taille = n->g->type->taille, egal = etiquette_neuve();
        adresse(n->g); pousse(); genere(n->d); pousse(); genere(n->c);
        o3(0x48, 0x89, 0xC2);                              /* rdx = nouvelle valeur */
        o1(0x5E); profondeur--; tire_rdi();                /* rsi = valeur attendue, rdi = objet */
        o3(0x48, 0x89, 0xF0); charge(n->g->type);
        echange_si_egal(taille);
        o3(0x0F, 0x94, 0xC1);                              /* sete cl */
        saut(0x84, egal);
        if (taille == 1) o2(0x88, 0x06); else if (taille == 2) o3(0x66, 0x89, 0x06); else if (taille == 4) o2(0x89, 0x06); else o3(0x48, 0x89, 0x06);
        ici(egal);
        o3(0x0F, 0xB6, 0xC1);
        return;
    }
    case N_COMPOSE: {
        Type *t = n->c->type;
        if (n->g->type->qual & Q_ATOMIC) { boucle_atomique(n->g, n->d, n->op, t, (int)n->val); return; }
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
        if (n->g->type->qual & Q_ATOMIC) {
            Type *t = reel(n->type) ? n->type : &t_long;
            boucle_atomique(n->g, constante(reel(t) ? bits_reels(t, n->val) : n->val, t), N_ADD, t, 1);
            return;
        }
        adresse(n->g); pousse();
        if (etendu(n->type)) {
            charge(n->type); pousse();                          /* l'ancienne valeur */
            immediat(n->val); convertit(&t_long, n->type);
            o3(0x48, 0x89, 0xC7);
            o1(0x48); o3(0x8B, 0x04, 0x24);                     /* mov rax,[rsp] */
            operation_reelle(N_ADD, n->type, 0);
            o1(0x48); o4(0x8B, 0x7C, 0x24, 0x08);               /* mov rdi,[rsp+8] */
            o3(0x48, 0x8B, 0x08); o3(0x48, 0x89, 0x0F); o4(0x48, 0x8B, 0x48, 0x08); o4(0x48, 0x89, 0x4F, 0x08);
            tire_rax(); o4(0x48, 0x83, 0xC4, 0x08); profondeur--;
            return;
        }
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
        if (etendu(n->type)) { x87_rax(0xDB, 5); o2(0xD9, 0xE0); depile_etendu(); }          /* fchs */
        else if (reel(n->type)) { o4(0x48, 0x0F, 0xBA, 0xF8); o1(n->type->taille == 4 ? 31 : 63); }          /* le bit de signe */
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
