static struct noeud *tube(struct entree *e)
{
    int non = 0;
    while (est(e, "!")) { prend(e); non = !non; }
    struct noeud *n = commande(e);
    if (voir(e) == T_TUBE) { prend(e); sauts(e); n = noeud(N_TUBE, n, tube(e)); }
    return non ? noeud(N_NON, n, NULL) : n;
}
static struct noeud *et_ou(struct entree *e)
{
    struct noeud *n = tube(e);
    while (!e->erreur && (voir(e) == T_ETET || voir(e) == T_OUOU)) {
        int t = voir(e) == T_ETET ? N_ET : N_OU;
        prend(e); sauts(e);
        n = noeud(t, n, tube(e));
    }
    return n;
}
static int fin_de_liste(struct entree *e)
{
    int j = voir(e);
    if (j == T_FIN || j == T_PF || j == T_DPV) return 1;
    return j == T_MOT && (est(e, "then") || est(e, "else") || est(e, "elif") || est(e, "fi") || est(e, "do") || est(e, "done") || est(e, "esac") || est(e, "}"));
}
static struct noeud *liste_cmd(struct entree *e)
{
    struct noeud *tout = NULL;
    sauts(e);
    while (!e->erreur && !fin_de_liste(e)) {
        struct noeud *n = et_ou(e);
        int j = voir(e);
        if (j == T_ET) n = noeud(N_FOND, n, NULL);
        tout = tout ? noeud(N_SUITE, tout, n) : n;
        if (j != T_PV && j != T_ET && j != T_NL) break;
        prend(e); sauts(e);
    }
    return tout;
}
/* une ligne complete de commandes (avec ses suites) ; 0 a la fin de l'entree */
static int analyse_ligne(struct entree *e, struct noeud **res)
{
    struct noeud *tout = NULL;
    e->premiere = 1; e->erreur = 0; *res = NULL; e->nactifs = 0;
    if (voir(e) == T_FIN) return 0;
    while (!e->erreur && voir(e) != T_NL && voir(e) != T_FIN) {
        struct noeud *n = et_ou(e);
        int j = voir(e);
        if (j == T_ET) n = noeud(N_FOND, n, NULL);
        tout = tout ? noeud(N_SUITE, tout, n) : n;
        if (j == T_PV || j == T_ET) prend(e);
        else if (j != T_NL && j != T_FIN) erreur(e, "symbole inattendu");
    }
    if (e->erreur) { statut = 2; e->pos = e->l.n; e->avance = 0; e->ndocs = 0; return 1; }
    if (voir(e) == T_NL) prend(e);
    *res = tout;
    return 1;
}

/* ---------- expansion ---------- */
enum { CITE = 1, DECOUPE = 2, COUPURE = 4 };
struct champ { struct tampon t, f; int vide_cite; };
static void met(struct champ *c, char x, int drapeau) { ajoute(&c->t, x); ajoute(&c->f, (char)(drapeau + 1)); }
static void met_s(struct champ *c, const char *s, int d) { while (s && *s) met(c, *s++, d); }
static void developpe(const char *s, struct champ *c, int guill, int doc);
static void execute(struct noeud *n);
static void execute_texte(const char *s);
static void quitte(int st);

static char *simple(const char *mot)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    ajoute_s(&c.t, ""); developpe(mot, &c, 0, 0);
    free(c.f.s);
    return c.t.s;
}
/* motif pour fnmatch : les caracteres cites sont proteges par \ */
static char *motif(const char *mot)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    struct tampon m = { 0 };
    ajoute_s(&m, ""); developpe(mot, &c, 0, 0);
    for (size_t i = 0; i < c.t.n; i++) {
        if ((c.f.s[i] - 1) & CITE && strchr("*?[]\\", c.t.s[i])) ajoute(&m, '\\');
        ajoute(&m, c.t.s[i]);
    }
    free(c.t.s); free(c.f.s);
    return m.s;
}
static long arith_expr(const char **p, int niveau, int *err);
static void blancs(const char **p) { while (**p == ' ' || **p == '\t' || **p == '\n') (*p)++; }
static long arith_primaire(const char **p, int *err)
{
    blancs(p);
    if (**p == '(') { (*p)++; long v = arith_expr(p, 0, err); blancs(p); if (**p == ')') (*p)++; else *err = 1; return v; }
    if (**p == '-') { (*p)++; return -arith_primaire(p, err); }
    if (**p == '+') { (*p)++; return arith_primaire(p, err); }
    if (**p == '!') { (*p)++; return !arith_primaire(p, err); }
    if (**p == '~') { (*p)++; return ~arith_primaire(p, err); }
    if (isdigit(**p)) { char *f; long v = strtol(*p, &f, 0); *p = f; return v; }
    if (isalpha(**p) || **p == '_') {
        char nom[64]; int k = 0;
        while ((isalnum(**p) || **p == '_') && k < 63) nom[k++] = *(*p)++;
        nom[k] = 0;
        blancs(p);
        const char *v = lit_var(nom);
        long x = v ? strtol(v, 0, 0) : 0;
        char op = **p, op2 = op ? (*p)[1] : 0;
        if ((op == '=' && op2 != '=') || (strchr("+-*/%", op) && op && op2 == '=')) {
            *p += op == '=' ? 1 : 2;
            long d = arith_expr(p, 0, err);
            if ((op == '/' || op == '%') && !d) { *err = 1; return 0; }
            x = op == '=' ? d : op == '+' ? x + d : op == '-' ? x - d : op == '*' ? x * d : op == '/' ? x / d : x % d;
            char num[24]; snprintf(num, sizeof num, "%ld", x); pose_var(nom, num, 0);
        }
        return x;
    }
    *err = 1;
    return 0;
}
