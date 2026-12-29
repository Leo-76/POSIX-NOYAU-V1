static int lbl_sortie, lbl_reprise, lbl_retour;
static long pointeur_resultat;
static void execute(Noeud *n)
{
    if (!n) return;
    int sortie = lbl_sortie, reprise = lbl_reprise;
    switch (n->genre) {
    case I_RIEN: return;
    case I_EXPR: genere(n->g); return;
    case I_BLOC: for (Noeud *i = n->init; i; i = i->suite) execute(i); return;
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
        ici(lbl_reprise);
        if (n->pas) genere(n->pas);
        saut(0xE9, debut);
        ici(lbl_sortie);
        break;
    }
    case I_FAIRE: {
        int debut = etiquette_neuve();
        lbl_sortie = etiquette_neuve(); lbl_reprise = etiquette_neuve();
        ici(debut);
        execute(n->g);
        ici(lbl_reprise);
        genere(n->c); teste(); saut(0x85, debut);
        ici(lbl_sortie);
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
        ici(lbl_sortie);
        break;
    case I_CAS: case I_MARQUE: ici(n->lbl); execute(n->g); return;
    case I_SORTIR: saut(0xE9, lbl_sortie); return;
    case I_CONTINUER: saut(0xE9, lbl_reprise); return;
    case I_ALLER: saut(0xE9, n->lbl); return;
    case I_RETOUR:
        if (n->g) genere(n->g);
        if (n->g && reel(fonction_courante->type->base)) vers_xmm(0);
        if (n->g && n->g->type->k == K_STRUCT && fonction_courante->type->base->k == K_STRUCT) {
            Type *t = n->g->type;
            if (t->taille > 16) {
                o3(0x48, 0x8B, 0xBD); d32(pointeur_resultat);      /* mov rdi,[rbp+p] */
                copie_bloc(t->taille);
            } else {
                long c = reserve_cadre(16);
                int cl[2], nm = classes(t, cl), ng = 0, nf = 0;
                if (!nm && t->taille) ERR_MOT(n->mot, "long double n'est pas compile par c17");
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
