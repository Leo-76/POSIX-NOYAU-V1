static int lbl_sortie, lbl_reprise, lbl_retour;
static long pointeur_resultat;
static long sp_courant;          /* place qui contient rsp pour la portee en cours */
static void restaure(void)
{
    if (fonction_vla) { o3(0x48, 0x8B, 0xA5); d32(sp_courant); }          /* mov rsp,[rbp+d] */
}
static void quitte(long garde) { if (sp_courant != garde) { sp_courant = garde; restaure(); } }
static void execute(Noeud *n)
{
    if (!n) return;
    int sortie = lbl_sortie, reprise = lbl_reprise;
    long garde = sp_courant;
    switch (n->genre) {
    case I_RIEN: return;
    case I_ASM: emet_assembleur(n); return;
    case I_EXPR: genere(n->g); return;
    case I_BLOC: for (Noeud *i = n->init; i; i = i->suite) execute(i); if (!n->val) quitte(garde); return;
    case I_TAILLE: genere(n->g); o3(0x48, 0x89, 0x85); d32(n->vt->cache); return;
    case I_VLA:
        genere(taille_exp(n->var->type));
        o4(0x48, 0x83, 0xC0, 0x0F); o4(0x48, 0x83, 0xE0, 0xF0); o3(0x48, 0x29, 0xC4);          /* rsp -= (n+15)&~15 */
        o3(0x48, 0x89, 0xA5); d32(n->var->offset);
        sp_courant = n->var->offset;
        return;
    case I_SI: {
        int sinon = etiquette_neuve(), fin = etiquette_neuve();
        genere(n->c); teste(); saut(0x84, sinon);
        execute(n->g); saut(0xE9, fin);
        ici(sinon); execute(n->d); ici(fin);
        return;
    }
    case I_POUR: {
        int debut = etiquette_neuve();
        lbl_sortie = etiquette_neuve(); lbl_reprise = etiquette_neuve();
        execute(n->init);
        ici(debut);
        if (n->c) { genere(n->c); teste(); saut(0x84, lbl_sortie); }
        execute(n->g);
        ici(lbl_reprise); restaure();
        if (n->pas) genere(n->pas);
        saut(0xE9, debut);
        ici(lbl_sortie); restaure();
        quitte(garde);
        break;
    }
    case I_FAIRE: {
        int debut = etiquette_neuve();
        lbl_sortie = etiquette_neuve(); lbl_reprise = etiquette_neuve();
        ici(debut);
        execute(n->g);
        ici(lbl_reprise); restaure();
        genere(n->c); teste(); saut(0x85, debut);
        ici(lbl_sortie); restaure();
        break;
    }
    case I_SELON:
        lbl_sortie = etiquette_neuve();
        genere(n->c);
        for (Noeud *c = n->cas; c; c = c->cas_suivant) {
            if (c->val >= -0x80000000L && c->val <= 0x7fffffffL) { o2(0x48, 0x3D); d32(c->val); }
            else { o2(0x48, 0xBF); octets(&sec[SEC_CODE], &c->val, 8); o3(0x48, 0x39, 0xF8); }
            saut(0x84, c->lbl);
        }
        saut(0xE9, n->defaut ? n->defaut->lbl : lbl_sortie);
        execute(n->g);
        ici(lbl_sortie); restaure();
        break;
    case I_CAS: case I_MARQUE: ici(n->lbl); restaure(); execute(n->g); return;
    case I_SORTIR: saut(0xE9, lbl_sortie); return;
    case I_CONTINUER: saut(0xE9, lbl_reprise); return;
    case I_ALLER: saut(0xE9, n->lbl); return;
    case I_RETOUR:
        if (n->g) genere(n->g);
        if (n->g && etendu(fonction_courante->type->base)) x87_rax(0xDB, 5);          /* rendu dans st0 */
        else if (n->g && reel(fonction_courante->type->base)) vers_xmm(0);
        if (n->g && n->g->type->k == K_STRUCT && fonction_courante->type->base->k == K_STRUCT) {
            Type *t = n->g->type;
            if (t->complexe && etendu(t->complexe)) { o3(0xDB, 0x68, 0x10); x87_rax(0xDB, 5); }          /* st0 reelle, st1 imaginaire */
            else if (t->taille > 16) {
                o3(0x48, 0x8B, 0xBD); d32(pointeur_resultat);      /* mov rdi,[rbp+p] */
                copie_bloc(t->taille);
            } else {
                long c = reserve_cadre(16);
                int cl[2], nm = classes(t, cl), ng = 0, nf = 0;
                if (!nm && t->taille) {
                    if (!que_des_etendus(t)) ERR_MOT(n->mot, "union avec long double par valeur : non compilee par c17");
                    x87_rax(0xDB, 5);
                }
                lea_local(7, c); copie_bloc(t->taille);
                for (int i = 0; i < nm; i++) {
                    if (cl[i] == C_SSE) { o3(0xF3, 0x0F, 0x7E); o1(0x85 | nf++ << 3); }          /* movq xmm,[rbp+d] */
                    else o3(0x48, 0x8B, ng++ ? 0x95 : 0x85);                                     /* rax puis rdx */
                    d32(c + 8 * i);
                }
            }
        }
        saut(0xE9, lbl_retour);
        return;
    default: ERR_MOT(n->mot, "instruction non compilee");
    }
    lbl_sortie = sortie; lbl_reprise = reprise;
}
