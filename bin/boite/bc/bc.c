static int bc_vrai(struct bn *n) { nb *a = bc_eval(n); int v = !bc_nul(a) && !bc_faute; free(a); return v; }
/* 0 continuer, 1 break, 2 continue, 3 return, 4 quit */
static int bc_execute(struct bn *n)
{
    if (bc_faute) return 0;
    int r;
    switch (n->genre) {
    case BN_CHAINE: for (char *p = n->texte; *p; p++) { putchar(*p); bc_col = *p == '\n' ? 0 : bc_col + 1; } return 0;
    case BN_EXPR: {
        nb *v = bc_eval(n->a);
        if (n->op && !bc_faute) { bc_ecrit(v); putchar('\n'); bc_col = 0; }
        free(v);
        return 0;
    }
    case BN_BLOC: for (struct bn *i = n->a; i; i = i->suite) if ((r = bc_execute(i)) || bc_faute) return r; return 0;
    case BN_SI: return bc_vrai(n->a) ? bc_execute(n->b) : n->c ? bc_execute(n->c) : 0;
    case BN_TANT: while (bc_vrai(n->a)) { r = bc_execute(n->b); if (r == 1) break; if (r >= 3) return r; } return 0;
    case BN_POUR:
        free(bc_eval(n->a));
        while (bc_vrai(n->c)) {
            r = bc_execute(n->b); if (r == 1) break; if (r >= 3) return r;
            free(bc_eval(n->d));
        }
        return 0;
    case BN_BREAK: return 1;
    case BN_CONTINUE: return 2;
    case BN_RETOUR: free(bc_valeur); bc_valeur = n->a ? bc_eval(n->a) : bc_petit(0); return 3;
    case BN_HALT: return 4;
    }
    return 0;
}
static int fait_bc(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        dprintf(2, "bc: %s non pris en charge (pas de bibliotheque mathematique)\n", av[i]);
        return 1;
    }
    bc_fichiers = av + i; bc_nf = ac - i;
    while (!bc_f && bc_if < bc_nf) { if (!(bc_f = fopen(bc_fichiers[bc_if], "r"))) echec(bc_fichiers[bc_if]); bc_if++; }
    if (!bc_f) bc_f = stdin;
    int tty = isatty(0);
    bc_suivant();
    while (bl != BL_FIN) {
        if (bl == BL_LIGNE || bc_est(";")) { bc_suivant(); continue; }
        if (bc_prend("define")) bc_definit();
        else {
            /* une ligne entiere est analysee puis executee ; quit agit des sa lecture */
            struct bn *bloc = bc_noeud(BN_BLOC, 0, 0), **fin = &bloc->a; int quitte = 0;
            while (!bc_faute) {
                *fin = bc_instruction();
                if ((*fin)->genre == BN_QUIT) quitte = 1;
                fin = &(*fin)->suite;
                if (!bc_prend(";") || bl == BL_LIGNE || bl == BL_FIN) break;
            }
            if (!bc_faute && bl != BL_LIGNE && bl != BL_FIN) bc_erreur("erreur de syntaxe");
            if (quitte) break;
            if (!bc_faute && bc_execute(bloc) == 4) break;
        }
        fflush(stdout);
        if (bc_faute) {
            if (!tty) return 1;
            bc_faute = 0;
            while (bl != BL_LIGNE && bl != BL_FIN) bc_suivant();
            bc_faute = 0;
        }
    }
    fflush(stdout);
    return bc_faute || erreur;
}
