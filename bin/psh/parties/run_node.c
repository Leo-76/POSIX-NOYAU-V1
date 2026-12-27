static int run_fonction(struct fonc *f, char **a, int n)
{
    char **sa = pos_args; int sn = pos_n;
    pos_args = a + 1; pos_n = n - 1;
    int st = run_node(f->corps);
    if (retour_flag) retour_flag = 0;
    pos_args = sa; pos_n = sn; return st;
}
static int run_node(struct node *nd);
static int run_sub(struct node *nd)
{
    if (nd->until == 7) {      /* { groupe } dans le meme shell */
        int sv[16][2], ns = 0; if (applique_redirs(nd->redirs, sv, &ns) < 0) { restaure(sv, ns); return 1; }
        int st = run_node(nd->a); fflush(stdout); restaure(sv, ns); return st;
    }
    fflush(stdout); pid_t p = fork();
    if (p == 0) { en_enfant = 1; if (applique_redirs(nd->redirs, NULL, NULL) < 0) _exit(1); int st = run_node(nd->a); fflush(stdout); _exit(st); }
    int st; while (waitpid(p, &st, 0) < 0 && errno == EINTR) ; return decode(st);
}
static int run_pipe(struct node *nd)
{
    int n = nd->ncmds, entree = 0; pid_t pids[64]; if (n > 64) n = 64;
    fflush(stdout);
    for (int i = 0; i < n; i++) {
        int t[2] = { -1, -1 }; if (i < n - 1 && pipe(t) < 0) { perror("psh: pipe"); return 1; }
        pid_t p = fork();
        if (p == 0) {
            en_enfant = 1;
            if (interactif) signaux_defaut();
            if (entree) { dup2(entree, 0); close(entree); }
            if (t[1] >= 0) { dup2(t[1], 1); close(t[1]); close(t[0]); }
            struct node *c = nd->cmds[i]; int st;
            if (c->type == N_SIMPLE) st = run_simple(c, 1); else st = run_node(c);
            fflush(stdout); _exit(st);
        }
        if (entree) close(entree);
        if (t[1] >= 0) { close(t[1]); entree = t[0]; }
        pids[i] = p;
    }
    int st = 0; for (int i = 0; i < n; i++) { int s; while (waitpid(pids[i], &s, 0) < 0 && errno == EINTR) ; if (i == n - 1) st = decode(s); }
    return st;
}
static int correspond(const char *valeur, const char *motif)
{
    struct champs r = { 0 }; expanse(motif, &r);
    size_t cap = 1; for (int i = 0; i < r.n; i++) cap += r.v[i].n * 2 + 2;
    char *p = malloc(cap); size_t l = 0;
    for (int i = 0; i < r.n; i++) {
        if (i) p[l++] = ' ';
        for (size_t k = 0; k < r.v[i].n; k++) { if (r.v[i].q[k] && strchr("*?[]\\", r.v[i].s[k])) p[l++] = '\\'; p[l++] = r.v[i].s[k]; }
    }
    p[l] = 0; int ok = !fnmatch(p, valeur, 0); free(p); return ok;
}
static int run_node(struct node *nd)
{
    int st = 0;
    if (!nd) return 0;
    if (nd->redirs && (nd->type == N_IF || nd->type == N_WHILE || nd->type == N_FOR || nd->type == N_CASE)) {
        int sv[16][2], ns = 0; fflush(stdout);
        if (applique_redirs(nd->redirs, sv, &ns) < 0) { restaure(sv, ns); return statut = 1; }
        struct redir *r = nd->redirs; nd->redirs = NULL; st = run_node(nd); nd->redirs = r; fflush(stdout); restaure(sv, ns); return st;
    }
    switch (nd->type) {
    case N_SIMPLE: st = run_simple(nd, 0); break;
    case N_PIPE: st = run_pipe(nd); break;
    case N_AND: st = run_node(nd->a); if (st == 0 && !boucle_stop && !boucle_cont && !retour_flag) st = run_node(nd->b); break;
    case N_OR: st = run_node(nd->a); if (st != 0 && !boucle_stop && !boucle_cont && !retour_flag) st = run_node(nd->b); break;
    case N_SEQ: st = run_node(nd->a); statut = st; if (!boucle_stop && !boucle_cont && !retour_flag) st = run_node(nd->b); break;
    case N_NOT: st = run_node(nd->a) ? 0 : 1; break;
    case N_BG: {
        fflush(stdout); pid_t p = fork();
        if (p == 0) { en_enfant = 1; signal(SIGINT, SIG_IGN); if (!isatty(0)) { int z = open("/dev/null", O_RDONLY); if (z >= 0) { dup2(z, 0); close(z); } } int s = run_node(nd->a); fflush(stdout); _exit(s); }
        dernier_bg = (int)p; if (interactif) printf("[%d]\n", (int)p); st = 0; break;
    }
    case N_IF: st = run_node(nd->a); statut = st; if (st == 0) st = run_node(nd->b); else if (nd->c) st = run_node(nd->c); else st = 0; break;
    case N_WHILE:
        for (;;) {
            int c = run_node(nd->a); statut = c;
            if (retour_flag || boucle_stop) break;
            if (nd->until ? c == 0 : c != 0) break;
            st = run_node(nd->b); statut = st;
            if (boucle_stop) { boucle_stop--; break; }
            if (boucle_cont) { if (--boucle_cont) break; }
            if (retour_flag) break;
        }
        break;
    case N_FOR: {
        char **vals = NULL; int nv = 0;
        if (nd->until == 2) { for (int i = 0; i < pos_n; i++) { vals = realloc(vals, sizeof(char *) * (size_t)(nv + 2)); vals[nv++] = pos_args[i]; } }
        else for (int i = 0; i < nd->nmots; i++) nv = expanse_mot(nd->mots[i], &vals, nv);
        for (int i = 0; i < nv; i++) {
            set_var(nd->nom, vals[i]); st = run_node(nd->a); statut = st;
            if (boucle_stop) { boucle_stop--; break; }
            if (boucle_cont) { if (--boucle_cont) break; }
            if (retour_flag) break;
        }
        break;
    }
    case N_SUB: st = run_sub(nd); break;
    case N_CASE: {
        char *v = expanse_texte(nd->nom);
        for (int i = 0, fait = 0; i < nd->ncmds && !fait; i++)
            for (int k = 0; k < nd->cmds[i]->nmots && !fait; k++)
                if (correspond(v, nd->cmds[i]->mots[k])) { st = run_node(nd->cmds[i]->a); fait = 1; }
        free(v); break;
    }
    case N_FUNC: { struct fonc *f = calloc(1, sizeof *f); f->nom = nd->nom; f->corps = nd->a; f->suiv = fonctions; fonctions = f; st = 0; break; }
    }
    statut = st; return st;
}
