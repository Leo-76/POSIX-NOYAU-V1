static int bc_est(const char *s) { return (bl == BL_OP || bl == BL_NOM) && !strcmp(bl_t, s); }
static int bc_prend(const char *s) { if (!bc_est(s)) return 0; bc_suivant(); return 1; }
static void bc_attend(const char *s) { if (!bc_prend(s)) bc_erreur("erreur de syntaxe"); }
static struct bn *bc_expr(int niveau);
static int bc_modifiable(const struct bn *n) { return n->genre == BN_VAR || n->genre == BN_CASE || n->genre == BN_SPECIAL; }
static struct bn *bc_primaire(void)
{
    struct bn *n;
    if (bc_faute) return bc_noeud(BN_VIDE, 0, 0);
    if (bl == BL_NOMBRE) { n = bc_noeud(BN_NOMBRE, 0, 0); n->texte = strdup(bl_t); bc_suivant(); return n; }
    if (bc_prend("(")) { n = bc_expr(0); bc_attend(")"); return n; }
    if (bc_prend("-")) return bc_noeud(BN_MOINS, bc_expr(6), 0);
    if (bc_prend("++") || bc_est("--")) {
        int op = bc_est("--") ? '-' : '+';
        if (op == '-') bc_suivant();
        n = bc_noeud(BN_AVANT, bc_primaire(), 0); n->op = op;
        if (!bc_modifiable(n->a)) bc_erreur("variable attendue");
        return n;
    }
    if (bl != BL_NOM) { bc_erreur("erreur de syntaxe"); return bc_noeud(BN_VIDE, 0, 0); }
    char nom[68]; strcpy(nom, bl_t); bc_suivant();
    if (!strcmp(nom, "scale") || !strcmp(nom, "ibase") || !strcmp(nom, "obase") || !strcmp(nom, "length") || !strcmp(nom, "sqrt")) {
        int special = !strcmp(nom, "ibase") ? 1 : !strcmp(nom, "obase") ? 2 : !strcmp(nom, "scale") && !bc_est("(") ? 0 : -1;
        if (special >= 0) { n = bc_noeud(BN_SPECIAL, 0, 0); n->op = special; }
        else { bc_attend("("); n = bc_noeud(BN_FONCTION, bc_expr(0), 0); n->op = nom[1] == 'c' ? 's' : nom[0] == 'l' ? 'l' : 'r'; bc_attend(")"); return n; }
    } else if (bc_prend("(")) {
        n = bc_noeud(BN_APPEL, 0, 0); n->nom = bc_symbole(nom);
        struct bn **fin = &n->a;
        while (!bc_est(")") && !bc_faute) {
            struct bn *x;
            /* un tableau passe en argument s'ecrit nom[] */
            x = bc_expr(0);
            *fin = bc_noeud(BN_EXPR, x, 0); fin = &(*fin)->suite;
            if (!bc_prend(",")) break;
        }
        bc_attend(")");
        return n;
    } else if (bc_prend("[")) {
        if (bc_prend("]")) { n = bc_noeud(BN_CASE, 0, 0); n->nom = bc_symbole(nom); return n; }
        n = bc_noeud(BN_CASE, bc_expr(0), 0); n->nom = bc_symbole(nom); bc_attend("]");
    } else { n = bc_noeud(BN_VAR, 0, 0); n->nom = bc_symbole(nom); }
    if (bc_est("++") || bc_est("--")) {
        struct bn *x = bc_noeud(BN_APRES, n, 0); x->op = bl_t[0]; bc_suivant();
        return x;
    }
    return n;
}
