static void restaure(struct sauve *s)
{
    while (s) {
        if (s->copie >= 0) { dup2(s->copie, s->fd); close(s->copie); } else close(s->fd);
        struct sauve *v = s; s = s->suiv; free(v);
    }
}

/* ---------- travaux ---------- */
static int code(int st) { return WIFEXITED(st) ? WEXITSTATUS(st) : WIFSIGNALED(st) ? 128 + WTERMSIG(st) : 128 + WSTOPSIG(st); }
static struct job *job_libre(void) { for (int i = 0; i < NJ; i++) if (!jobs[i].pgid) return &jobs[i]; return NULL; }
static void premier_plan(struct job *j)
{
    if (interactif) tcsetpgrp(0, j->pgid);
    int arretes = 0;
    while (j->vivants > arretes) {
        int st; pid_t p = waitpid(-j->pgid, &st, WUNTRACED);
        if (p < 0) { if (errno == EINTR) continue; break; }
        if (WIFSTOPPED(st)) arretes++;
        else { j->vivants--; if (WIFSIGNALED(st) && WTERMSIG(st) == SIGINT) write(1, "\n", 1); }
        if (p == j->dernier || WIFSTOPPED(st)) statut = code(st);
    }
    if (interactif) tcsetpgrp(0, shell_pgid);
    if (j->vivants && arretes) { j->arrete = 1; printf("\n[%d] suspendu  %s\n", (int)(j - jobs) + 1, j->cmd); }
    else j->pgid = 0;
}
static void ramasse(void)
{
    for (int i = 0; i < NJ; i++) if (jobs[i].pgid) {
        int st; pid_t p;
        while ((p = waitpid(-jobs[i].pgid, &st, WNOHANG | WUNTRACED)) > 0) {
            if (WIFSTOPPED(st)) jobs[i].arrete = 1;
            else { jobs[i].vivants--; if (p == jobs[i].dernier) jobs[i].statut = code(st); }
        }
        if (jobs[i].vivants <= 0 || p < 0) {
            if (interactif) printf("[%d] termine (%d)  %s\n", i + 1, jobs[i].statut, jobs[i].cmd);
            jobs[i].pgid = 0;
        }
    }
}
static struct job *choisit(const char *a)
{
    if (a) { int i = atoi(a + (*a == '%')) - 1; return i >= 0 && i < NJ && jobs[i].pgid ? &jobs[i] : NULL; }
    for (int i = NJ - 1; i >= 0; i--) if (jobs[i].pgid) return &jobs[i];
    return NULL;
}
/* texte abrege d'une commande, pour la liste des travaux */
static void decrit(struct noeud *n, struct tampon *t)
{
    if (!n) return;
    if (n->type == N_CMD) {
        for (int i = 0; i < n->mots.n; i++) { if (i) ajoute(t, ' '); ajoute_s(t, n->mots.v[i]); }
        for (struct redir *r = n->redirs; r; r = r->suiv) {
            static const char *const op[] = { "<", ">", ">>", ">|", "<>", "<&", ">&", "<<" };
            ajoute(t, ' '); ajoute_s(t, op[r->type]); ajoute_s(t, r->mot);
        }
        return;
    }
    if (n->type == N_TUBE || n->type == N_ET || n->type == N_OU || n->type == N_SUITE) {
        decrit(n->a, t); ajoute_s(t, n->type == N_TUBE ? " | " : n->type == N_ET ? " && " : n->type == N_OU ? " || " : "; "); decrit(n->b, t); return;
    }
    ajoute_s(t, n->type == N_SOUS ? "( ... )" : n->type == N_SI ? "if ..." : n->type == N_POUR ? "for ..." : n->type == N_CAS ? "case ..." : "{ ... }");
}

/* ---------- pieges ---------- */
static void note(int s) { if (s > 0 && s < NSIG) recu[s] = 1; }
static void disposition(int s, sighandler_t h) { struct sigaction a = { { h }, 0, 0, 0 }; sigaction(s, &a, 0); }
static void verifie_pieges(void)
{
    for (int s = 1; s < NSIG; s++) if (recu[s]) {
        recu[s] = 0;
        if (pieges[s] && *pieges[s]) { int st = statut; execute_texte(pieges[s]); statut = st; }
    }
}
static void quitte(int st)
{
    char *p = pieges[0];
    statut = st;
    if (p) { pieges[0] = 0; execute_texte(p); }     /* le code de sortie reste st */
    exit(st);
}
/* dans un processus fils : les pieges attrapes reprennent leur action par defaut */
static void fils(void)
{
    for (int s = 1; s < NSIG; s++) if (pieges[s] && *pieges[s]) { disposition(s, SIG_DFL); pieges[s] = 0; }
    pieges[0] = 0; sous_shell = 1;
}

/* ---------- commandes internes ---------- */
static int nombre_signal(const char *s)
{
    static const char *const noms[] = { "EXIT", "HUP", "INT", "QUIT", "ILL", "TRAP", "ABRT", "BUS", "FPE", "KILL", "USR1", "SEGV", "USR2", "PIPE", "ALRM", "TERM" };
    if (isdigit(*s)) { int n = atoi(s); return n < NSIG ? n : -1; }
    if (!strncmp(s, "SIG", 3)) s += 3;
    for (int i = 0; i < 16; i++) if (!strcmp(s, noms[i])) return i;
    return !strcmp(s, "CHLD") ? SIGCHLD : !strcmp(s, "CONT") ? SIGCONT : !strcmp(s, "STOP") ? SIGSTOP : !strcmp(s, "TSTP") ? SIGTSTP : -1;
}
static int test_expr(char **a, int *i, int n);
static int test_primaire(char **a, int *i, int n)
{
    if (*i >= n) return 0;
    char *x = a[*i];
    if (!strcmp(x, "!") && *i + 1 < n) { (*i)++; return !test_primaire(a, i, n); }
    if (*i + 2 < n) {
        char *o = a[*i + 1], *y = a[*i + 2];
        int r = -1;
        if (!strcmp(o, "=")) r = !strcmp(x, y);
        else if (!strcmp(o, "!=")) r = !!strcmp(x, y);
        else if (*o == '-' && strlen(o) == 3) {
            long p = strtol(x, 0, 10), q = strtol(y, 0, 10);
            r = !strcmp(o, "-eq") ? p == q : !strcmp(o, "-ne") ? p != q : !strcmp(o, "-lt") ? p < q
              : !strcmp(o, "-le") ? p <= q : !strcmp(o, "-gt") ? p > q : !strcmp(o, "-ge") ? p >= q : -1;
        }
        if (r >= 0) { *i += 3; return r; }
    }
    if (!strcmp(x, "(") && *i + 1 < n) { (*i)++; int r = test_expr(a, i, n); if (*i < n && !strcmp(a[*i], ")")) (*i)++; return r; }
    if (x[0] == '-' && x[1] && !x[2] && *i + 1 < n && strchr("nzefdrwxsphLcbS t", x[1])) {
        char *y = a[*i + 1]; struct stat s; int ok;
        *i += 2;
        switch (x[1]) {
        case 'n': return *y != 0;
        case 'z': return !*y;
        case 't': return isatty(atoi(y));
        case 'r': return !access(y, R_OK);
        case 'w': return !access(y, W_OK);
        case 'x': return !access(y, X_OK);
        }
        if (x[1] == 'h' || x[1] == 'L') return !lstat(y, &s) && S_ISLNK(s.st_mode);
        ok = !stat(y, &s);
        if (!ok) return 0;
        return x[1] == 'e' ? 1 : x[1] == 'f' ? S_ISREG(s.st_mode) : x[1] == 'd' ? S_ISDIR(s.st_mode) : x[1] == 's' ? s.st_size > 0
             : x[1] == 'p' ? S_ISFIFO(s.st_mode) : x[1] == 'c' ? S_ISCHR(s.st_mode) : 0;
    }
    (*i)++;
    return *x != 0;
}
