/* priorites : || 1, && 2, ! 3, comparaisons 4, affectations 5, + - 6, * / % 7, ^ 8 */
static struct bn *bc_expr(int niveau)
{
    struct bn *g;
    if (bc_prend("!")) g = bc_noeud(BN_NON, bc_expr(3), 0);
    else g = bc_primaire();
    for (;;) {
        if (bl != BL_OP || bc_faute) return g;
        static const struct { const char *s; int p, op; } t[] = {
            { "||", 1, 0 }, { "&&", 2, 0 }, { "==", 3, 'e' }, { "!=", 3, 'n' }, { "<=", 3, 'i' }, { ">=", 3, 's' }, { "<", 3, '<' }, { ">", 3, '>' },
            { "=", 4, 0 }, { "+=", 4, '+' }, { "-=", 4, '-' }, { "*=", 4, '*' }, { "/=", 4, '/' }, { "%=", 4, '%' }, { "^=", 4, '^' },
            { "+", 5, '+' }, { "-", 5, '-' }, { "*", 6, '*' }, { "/", 6, '/' }, { "%", 6, '%' }, { "^", 7, '^' } };
        int k = 0, nt = sizeof t / sizeof *t;
        while (k < nt && strcmp(bl_t, t[k].s)) k++;
        if (k == nt) return g;
        int p = t[k].p;
        if (p == 4) {
            if (!bc_modifiable(g)) return g;
            bc_suivant();
            struct bn *n = bc_noeud(BN_AFFECTE, g, bc_expr(4)); n->op = t[k].op; g = n;
            continue;
        }
        if (p < niveau) return g;
        bc_suivant();
        struct bn *d = bc_expr(p == 7 ? p : p + 1);
        g = bc_noeud(p == 1 ? BN_OU : p == 2 ? BN_ET : BN_BINAIRE, g, d); g->op = t[k].op;
    }
}
static struct bn *bc_instruction(void);
static struct bn *bc_bloc(void)               /* apres { */
{
    struct bn *n = bc_noeud(BN_BLOC, 0, 0), **fin = &n->a;
    while (!bc_faute) {
        while (bc_prend(";") || (bl == BL_LIGNE && (bc_suivant(), 1))) {}
        if (bc_prend("}")) return n;
        if (bl == BL_FIN) { bc_erreur("} manquante"); break; }
        *fin = bc_instruction(); fin = &(*fin)->suite;
    }
    return n;
}
static void bc_lignes(void) { while (bl == BL_LIGNE) bc_suivant(); }
static struct bn *bc_instruction(void)
{
    struct bn *n;
    if (bl == BL_CHAINE) { n = bc_noeud(BN_CHAINE, 0, 0); n->texte = strdup(bl_t); bc_suivant(); return n; }
    if (bc_prend("{")) return bc_bloc();
    if (bc_prend("if")) {
        bc_attend("("); n = bc_noeud(BN_SI, bc_expr(0), 0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        if (bc_prend("else")) { bc_lignes(); n->c = bc_instruction(); }
        return n;
    }
    if (bc_prend("while")) {
        bc_attend("("); n = bc_noeud(BN_TANT, bc_expr(0), 0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        return n;
    }
    if (bc_prend("for")) {
        bc_attend("("); n = bc_noeud(BN_POUR, 0, 0);
        n->a = bc_expr(0); bc_attend(";"); n->c = bc_expr(0); bc_attend(";"); n->d = bc_expr(0); bc_attend(")");
        bc_lignes(); n->b = bc_instruction();
        return n;
    }
    if (bc_prend("break")) return bc_noeud(BN_BREAK, 0, 0);
    if (bc_prend("continue")) return bc_noeud(BN_CONTINUE, 0, 0);
    if (bc_prend("quit")) return bc_noeud(BN_QUIT, 0, 0);
    if (bc_prend("halt")) return bc_noeud(BN_HALT, 0, 0);
    if (bc_prend("return")) {
        n = bc_noeud(BN_RETOUR, 0, 0);
        if (bl != BL_LIGNE && bl != BL_FIN && !bc_est(";") && !bc_est("}")) n->a = bc_expr(0);
        return n;
    }
    /* une expression entre parentheses est affichee meme si elle affecte */
    int parenthese = bc_est("(");
    struct bn *e = bc_expr(0);
    n = bc_noeud(BN_EXPR, e, 0); n->op = e->genre != BN_AFFECTE || parenthese;
    return n;
}
static struct bn *bc_liste_noms(const char *fin)
{
    struct bn *tete = NULL, **q = &tete;
    while (bl == BL_NOM) {
        struct bn *n = bc_noeud(BN_VAR, 0, 0); n->nom = bc_symbole(bl_t); bc_suivant();
        if (bc_prend("[")) { bc_attend("]"); n->genre = BN_CASE; }
        *q = n; q = &n->suite;
        if (!bc_prend(",")) break;
    }
    if (fin) bc_attend(fin);
    return tete;
}
static void bc_definit(void)
{
    if (bl != BL_NOM) { bc_erreur("nom de fonction attendu"); return; }
    int f = bc_symbole(bl_t); bc_suivant();
    bc_attend("(");
    struct bn *params = bc_liste_noms(")"), *autos = NULL;
    bc_lignes(); bc_attend("{"); bc_lignes();
    if (bc_prend("auto")) autos = bc_liste_noms(NULL);
    struct bn *corps = bc_bloc();
    if (!bc_faute) bsyms[f].params = params, bsyms[f].autos = autos, bsyms[f].corps = corps;
}

/* ---------- execution ---------- */
static nb *bc_valeur; static int bc_prof;
static nb *bc_eval(struct bn *n);
static int bc_execute(struct bn *n);
static nb **bc_case(struct bn *n)
{
    nb *i = n->a ? bc_eval(n->a) : bc_petit(0);
    long k = bc_long(i); free(i);
    if (k < 0 || k >= 65536) { bc_erreur("indice hors limites"); k = 0; }
    struct bt *t = &bsyms[n->nom].t;
    if (k >= t->n) {
        t->v = realloc(t->v, (k + 16) * sizeof *t->v);
        for (long j = t->n; j < k + 16; j++) t->v[j] = bc_petit(0);
        t->n = k + 16;
    }
    return &t->v[k];
}
static nb *bc_lis_var(struct bn *n, nb **emplacement)
{
    if (n->genre == BN_SPECIAL) return bc_petit(n->op == 1 ? bc_ibase : n->op == 2 ? bc_obase : bc_ech);
    return bc_copie(n->genre == BN_VAR ? bsyms[n->nom].v : *emplacement);
}
static void bc_pose(struct bn *n, nb **emplacement, const nb *v)
{
    if (n->genre == BN_SPECIAL) {
        long x = bc_long(v);
        if (n->op == 1) bc_ibase = x < 2 ? 2 : x > 16 ? 16 : x;
        else if (n->op == 2) bc_obase = x < 2 ? 2 : x > 99 ? 99 : x;
        else bc_ech = x < 0 ? 0 : x > 99 ? 99 : x;
        return;
    }
    if (n->genre == BN_VAR) emplacement = &bsyms[n->nom].v;
    free(*emplacement); *emplacement = bc_copie(v);
}
static nb *bc_calcule(int op, const nb *a, const nb *b)
{
    switch (op) {
    case '+': return bc_somme(a, b, 0);
    case '-': return bc_somme(a, b, 1);
    case '*': return bc_mul(a, b);
    case '/': return bc_div(a, b, bc_ech);
    case '%': return bc_mod(a, b);
    case '^': return bc_puissance(a, b);
    }
    int c = bc_compare(a, b);
    return bc_petit(op == 'e' ? c == 0 : op == 'n' ? c != 0 : op == 'i' ? c <= 0 : op == 's' ? c >= 0 : op == '<' ? c < 0 : c > 0);
}
static nb *bc_appel(struct bn *n)
{
    struct bsym *f = &bsyms[n->nom];
    if (!f->corps) { bc_erreur("fonction non definie"); return bc_petit(0); }
    if (bc_prof >= 64) { bc_erreur("recursion trop profonde"); return bc_petit(0); }
    struct { int s, tableau; nb *v; struct bt t; } pile[32], neuf[32]; int np = 0;
    struct bn *p = f->params, *a = n->a, *corps = f->corps, *autos = f->autos;
    /* les arguments sont calcules avant de masquer quoi que ce soit */
    for (; p && a && np < 32; p = p->suite, a = a->suite, np++) {
        neuf[np].s = p->nom; neuf[np].tableau = p->genre == BN_CASE; neuf[np].v = NULL; neuf[np].t = (struct bt){ 0 };
        if (neuf[np].tableau) {
            if (a->a->genre != BN_CASE) { bc_erreur("tableau attendu"); break; }
            struct bt *src = &bsyms[a->a->nom].t;
            neuf[np].t.n = src->n; neuf[np].t.v = malloc((src->n + 1) * sizeof(nb *));
            for (int i = 0; i < src->n; i++) neuf[np].t.v[i] = bc_copie(src->v[i]);
        } else neuf[np].v = bc_eval(a->a);
    }
    if (!bc_faute && (p || a)) bc_erreur("nombre d'arguments incorrect");
    for (p = autos; p && np < 32; p = p->suite, np++) {
        neuf[np].s = p->nom; neuf[np].tableau = p->genre == BN_CASE; neuf[np].v = neuf[np].tableau ? NULL : bc_petit(0); neuf[np].t = (struct bt){ 0 };
    }
    if (bc_faute) return bc_petit(0);
    for (int i = 0; i < np; i++) {
        struct bsym *s = &bsyms[neuf[i].s];
        pile[i].s = neuf[i].s; pile[i].tableau = neuf[i].tableau;
        if (neuf[i].tableau) pile[i].t = s->t, s->t = neuf[i].t;
        else pile[i].v = s->v, s->v = neuf[i].v;
    }
    bc_prof++;
    int r = bc_execute(corps);
    bc_prof--;
    nb *v = r == 3 && bc_valeur ? bc_valeur : bc_petit(0);
    bc_valeur = NULL;
    while (np--) {
        struct bsym *s = &bsyms[pile[np].s];
        if (pile[np].tableau) { for (int i = 0; i < s->t.n; i++) free(s->t.v[i]); free(s->t.v); s->t = pile[np].t; }
        else free(s->v), s->v = pile[np].v;
    }
    return v;
}
