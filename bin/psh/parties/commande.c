/* ---------------- analyseur syntaxique ---------------- */
static int erreur_syntaxe;
static struct tok *tk(void) { return &toks[ptok]; }
static int est_mot(const char *kw) { return tk()->type == T_MOT && !strcmp(tk()->mot, kw); }
static void saute_nl(void) { while (tk()->type == T_NL) ptok++; }
static void echec(void) { erreur_syntaxe = 1; if (tk()->type == T_FIN) incomplet = 1; }
static struct node *liste(const char **fins);
static struct node *commande(void);

static int est_fin(const char **fins)
{
    if (tk()->type == T_RP || tk()->type == T_DSEMI) return 1;
    if (tk()->type != T_MOT) return 0;
    for (; fins && *fins; fins++) if (!strcmp(tk()->mot, *fins)) return 1;
    return 0;
}
static int est_nom(const char *s) { if (!(isalpha((unsigned char)*s) || *s == '_')) return 0; for (; *s; s++) if (!(isalnum((unsigned char)*s) || *s == '_')) return 0; return 1; }

static void lit_redirs(struct redir **r)
{
    for (;;) {
        int t = tk()->type;
        if (t == T_HERE) {
            struct redir *h = calloc(1, sizeof *h); h->fd = tk()->fd; h->type = 5; h->cible = tk()->mot; h->litteral = tk()->litteral; ptok++;
            struct redir **q = r; while (*q) q = &(*q)->suiv; *q = h; continue;
        }
        if (t != T_LT && t != T_GT && t != T_APP && t != T_DUPO && t != T_DUPI) return;
        int fd = tk()->fd; ptok++;
        if (tk()->type != T_MOT) { echec(); return; }
        struct redir *n = calloc(1, sizeof *n);
        n->fd = fd; n->cible = tk()->mot; ptok++;
        n->type = t == T_LT ? 0 : t == T_GT ? 1 : t == T_APP ? 2 : t == T_DUPO ? 3 : 4;
        struct redir **p = r; while (*p) p = &(*p)->suiv; *p = n;
    }
}
static struct node *simple(void)
{
    struct node *n = nouveau(N_SIMPLE);
    for (;;) {
        lit_redirs(&n->redirs); if (erreur_syntaxe) return n;
        if (tk()->type != T_MOT) break;
        char *m = tk()->mot;
        char *eq = strchr(m, '=');
        if (n->nmots == 0 && eq && eq != m && memchr(m, '=', (size_t)(eq - m) + 1) && ({ char sv = *eq; *eq = 0; int ok = est_nom(m); *eq = sv; ok; })) {
            n->assign = realloc(n->assign, sizeof(char *) * (size_t)(n->nassign + 1)); n->assign[n->nassign++] = m; ptok++; continue;
        }
        n->mots = realloc(n->mots, sizeof(char *) * (size_t)(n->nmots + 1)); n->mots[n->nmots++] = m; ptok++;
    }
    if (n->nmots == 0 && n->nassign == 0 && !n->redirs) echec();
    return n;
}
static struct node *pipeline(void)
{
    int nega = 0;
    if (est_mot("!")) { nega = 1; ptok++; }
    struct node *c = commande();
    if (erreur_syntaxe) return c;
    if (tk()->type == T_PIPE) {
        struct node *p = nouveau(N_PIPE); p->cmds = malloc(sizeof(struct node *)); p->cmds[0] = c; p->ncmds = 1;
        while (tk()->type == T_PIPE) {
            ptok++; saute_nl();
            struct node *s = commande(); if (erreur_syntaxe) return p;
            p->cmds = realloc(p->cmds, sizeof(struct node *) * (size_t)(p->ncmds + 1)); p->cmds[p->ncmds++] = s;
        }
        c = p;
    }
    if (nega) { struct node *n = nouveau(N_NOT); n->a = c; return n; }
    return c;
}
static struct node *et_ou(void)
{
    struct node *g = pipeline();
    while (!erreur_syntaxe && (tk()->type == T_AND || tk()->type == T_OR)) {
        int t = tk()->type == T_AND ? N_AND : N_OR; ptok++; saute_nl();
        struct node *n = nouveau(t); n->a = g; n->b = pipeline(); g = n;
    }
    return g;
}
static struct node *liste(const char **fins)
{
    struct node *res = NULL;
    for (;;) {
        saute_nl();
        if (tk()->type == T_FIN || est_fin(fins)) break;
        struct node *c = et_ou(); if (erreur_syntaxe) return res;
        if (tk()->type == T_BG) { struct node *b = nouveau(N_BG); b->a = c; c = b; ptok++; }
        else if (tk()->type == T_SEMI || tk()->type == T_NL) ptok++;
        else if (!(tk()->type == T_FIN || est_fin(fins))) { echec(); return res; }
        if (res) { struct node *s = nouveau(N_SEQ); s->a = res; s->b = c; res = s; } else res = c;
    }
    return res;
}
static void attend(const char *kw) { saute_nl(); if (est_mot(kw)) ptok++; else echec(); }
static struct node *commande(void)
{
    struct node *n;
    if (est_mot("if")) {
        ptok++; n = nouveau(N_IF);
        static const char *f1[] = { "then", NULL }, *f2[] = { "elif", "else", "fi", NULL };
        n->a = liste(f1); attend("then"); if (erreur_syntaxe) return n;
        n->b = liste(f2);
        if (est_mot("elif")) { tk()->mot = "if"; n->c = commande(); return n; }
        if (est_mot("else")) { ptok++; static const char *f3[] = { "fi", NULL }; n->c = liste(f3); }
        attend("fi");
    } else if (est_mot("for")) {
        ptok++; n = nouveau(N_FOR);
        if (tk()->type != T_MOT) { echec(); return n; }
        n->nom = tk()->mot; ptok++; saute_nl();
        if (est_mot("in")) {
            ptok++;
            while (tk()->type == T_MOT && !(tk()->type == T_MOT && 0)) { n->mots = realloc(n->mots, sizeof(char *) * (size_t)(n->nmots + 1)); n->mots[n->nmots++] = tk()->mot; ptok++; }
        } else n->nom = n->nom, n->until = 2;   /* sans in : "$@" */
        if (tk()->type == T_SEMI || tk()->type == T_NL) ptok++;
        attend("do"); static const char *f[] = { "done", NULL }; n->a = liste(f); attend("done");
    } else if (est_mot("case")) {
        ptok++; n = nouveau(N_CASE);
        if (tk()->type != T_MOT) { echec(); return n; }
        n->nom = tk()->mot; ptok++; attend("in");
        while (!erreur_syntaxe) {
            saute_nl();
            if (est_mot("esac")) break;
            if (tk()->type == T_LP) ptok++;
            struct node *it = nouveau(N_SEQ);
            for (;;) {
                if (tk()->type != T_MOT) { echec(); return n; }
                it->mots = realloc(it->mots, sizeof(char *) * (size_t)(it->nmots + 1)); it->mots[it->nmots++] = tk()->mot; ptok++;
                if (tk()->type != T_PIPE) break;
                ptok++;
            }
            if (tk()->type != T_RP) { echec(); return n; }
            ptok++; static const char *f[] = { "esac", NULL }; it->a = liste(f);
            n->cmds = realloc(n->cmds, sizeof *n->cmds * (size_t)(n->ncmds + 1)); n->cmds[n->ncmds++] = it;
            if (erreur_syntaxe) return n;
            if (tk()->type == T_DSEMI) ptok++; else break;
        }
        attend("esac");
    } else if (est_mot("while") || est_mot("until")) {
        n = nouveau(N_WHILE); n->until = est_mot("until"); ptok++;
        static const char *f1[] = { "do", NULL }, *f2[] = { "done", NULL };
        n->a = liste(f1); attend("do"); if (erreur_syntaxe) return n; n->b = liste(f2); attend("done");
    } else if (tk()->type == T_LP) {
        ptok++; n = nouveau(N_SUB); n->a = liste(NULL);
        if (tk()->type == T_RP) ptok++; else echec();
    } else if (est_mot("{")) {
        ptok++; static const char *f[] = { "}", NULL }; n = liste(f); if (!n) n = nouveau(N_SEQ);
        if (est_mot("}")) ptok++; else echec();
        struct node *w = nouveau(N_SUB); w->a = n; w->until = 7; n = w;   /* groupe : meme shell */
    } else if (tk()->type == T_MOT && tk()[1].type == T_LP && tk()[2].type == T_RP && est_nom(tk()->mot)) {
        n = nouveau(N_FUNC); n->nom = tk()->mot; ptok += 3; saute_nl(); n->a = commande(); return n;
    } else return simple();
    if (!erreur_syntaxe) lit_redirs(&n->redirs);
    return n;
}
