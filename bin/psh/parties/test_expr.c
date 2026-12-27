/* mot -> liste d'arguments (decoupe + glob) */
static int expanse_mot(const char *m, char ***out, int n)
{
    struct champs r = { 0 }; expanse(m, &r);
    for (int i = 0; i < r.n; i++) {
        struct champ *c = &r.v[i]; int joker = 0;
        for (size_t k = 0; k < c->n; k++) if (!c->q[k] && strchr("*?[", c->s[k])) joker = 1;
        if (joker) {
            char *pat = malloc(c->n * 2 + 1); size_t l = 0;
            for (size_t k = 0; k < c->n; k++) { if (c->q[k] && strchr("*?[\\", c->s[k])) pat[l++] = '\\'; pat[l++] = c->s[k]; }
            pat[l] = 0; glob_t g;
            if (glob(pat, 0, NULL, &g) == 0) { for (size_t k = 0; k < g.gl_pathc; k++) { *out = realloc(*out, sizeof(char *) * (size_t)(n + 2)); (*out)[n++] = strdup(g.gl_pathv[k]); } globfree(&g); free(pat); continue; }
            free(pat);
        }
        *out = realloc(*out, sizeof(char *) * (size_t)(n + 2)); (*out)[n++] = c->s ? c->s : strdup("");
    }
    if (*out) (*out)[n] = NULL;
    return n;
}
static char *expanse_texte(const char *m)    /* sans decoupe ni glob : affectations, cibles de redirection */
{
    struct champs r = { 0 }; expanse(m, &r);
    size_t l = 0; char *s = malloc(1); s[0] = 0;
    for (int i = 0; i < r.n; i++) { if (i) { s = realloc(s, l + 2); s[l++] = ' '; } s = realloc(s, l + r.v[i].n + 1); memcpy(s + l, r.v[i].s ? r.v[i].s : "", r.v[i].n); l += r.v[i].n; s[l] = 0; }
    return s;
}

/* texte d'un document en ligne non protege : $ ` $(...) et \ devant $ ` \ ou fin de ligne */
static char *expanse_here(const char *p)
{
    size_t cap = 256, l = 0; char *o = malloc(cap);
    while (*p) {
        const char *t = p; size_t n = 1; char *txt = NULL;
        if (*p == '\\' && p[1] == '\n') { p += 2; continue; }
        if (*p == '\\' && p[1] && strchr("$`\\", p[1])) { t = p + 1; p += 2; }
        else if (*p == '$' || *p == '`') {
            size_t used = 0; txt = expanse_un(p, &used);
            if (used) { p += used; t = txt ? txt : ""; n = strlen(t); } else p++;
        } else p++;
        if (l + n + 1 > cap) { cap = (l + n) * 2; o = realloc(o, cap); }
        memcpy(o + l, t, n); l += n; free(txt);
    }
    o[l] = 0; return o;
}
static int fichier_here(const struct redir *r)
{
    const char *tmp = get_var("TMPDIR"); char chem[4096]; snprintf(chem, sizeof chem, "%s/pshXXXXXX", tmp && *tmp ? tmp : "/tmp");
    int fd = mkstemp(chem); if (fd < 0) return -1;
    unlink(chem);
    char *txt = r->litteral ? strdup(r->cible) : expanse_here(r->cible);
    size_t n = strlen(txt), fait = 0;
    while (fait < n) { ssize_t w = write(fd, txt + fait, n - fait); if (w <= 0) { if (w < 0 && errno == EINTR) continue; free(txt); close(fd); return -1; } fait += (size_t)w; }
    free(txt); lseek(fd, 0, SEEK_SET); return fd;
}

/* ---------------- execution ---------------- */
struct fonc { char *nom; struct node *corps; struct fonc *suiv; };
static struct fonc *fonctions;
static int parse_et_lance(const char *src, int silencieux);
static int run_script_texte(const char *src) { return parse_et_lance(src, 0); }

static char *capture(const char *cmd)
{
    int p[2]; if (pipe(p) < 0) return strdup("");
    fflush(stdout);
    pid_t f = fork();
    if (f == 0) { en_enfant = 1; close(p[0]); dup2(p[1], 1); close(p[1]); int s = run_script_texte(cmd); fflush(stdout); _exit(s); }
    close(p[1]);
    size_t cap = 256, l = 0; char *buf = malloc(cap); ssize_t n;
    while ((n = read(p[0], buf + l, cap - l - 1)) > 0 || (n < 0 && errno == EINTR)) { if (n > 0) l += (size_t)n; if (cap - l < 128) { cap *= 2; buf = realloc(buf, cap); } }
    close(p[0]); int st; waitpid(f, &st, 0);
    while (l && buf[l - 1] == '\n') l--;
    buf[l] = 0; return buf;
}
static int decode(int st) { return WIFEXITED(st) ? WEXITSTATUS(st) : WIFSIGNALED(st) ? 128 + WTERMSIG(st) : 1; }

static int applique_redirs(struct redir *r, int sauve[][2], int *ns)
{
    for (; r; r = r->suiv) {
        char *cible = r->type == 5 ? strdup("<<") : expanse_texte(r->cible); int fd;
        if (sauve && *ns < 16) { int cp = fcntl(r->fd, F_DUPFD, 10); sauve[*ns][0] = r->fd; sauve[*ns][1] = cp; (*ns)++; if (cp >= 0) fcntl(cp, F_SETFD, FD_CLOEXEC); }
        if (r->type == 5) {
            fd = fichier_here(r);
            if (fd < 0) { fprintf(stderr, "psh: <<: %s\n", strerror(errno)); free(cible); return -1; }
            if (fd != r->fd) { dup2(fd, r->fd); close(fd); }
        } else if (r->type == 3 || r->type == 4) {
            if (!strcmp(cible, "-")) close(r->fd);
            else if (dup2(atoi(cible), r->fd) < 0) { fprintf(stderr, "psh: %s: descripteur invalide\n", cible); free(cible); return -1; }
        } else {
            int fl = r->type == 0 ? O_RDONLY : r->type == 1 ? O_WRONLY | O_CREAT | O_TRUNC : O_WRONLY | O_CREAT | O_APPEND;
            fd = open(cible, fl, 0666);
            if (fd < 0) { fprintf(stderr, "psh: %s: %s\n", cible, strerror(errno)); free(cible); return -1; }
            if (fd != r->fd) { dup2(fd, r->fd); close(fd); }
        }
        free(cible);
    }
    return 0;
}
static void restaure(int sauve[][2], int ns)
{
    for (int i = ns - 1; i >= 0; i--) { if (sauve[i][1] >= 0) { dup2(sauve[i][1], sauve[i][0]); close(sauve[i][1]); } else close(sauve[i][0]); }
}

static int test_expr(char **a, int n)
{
    if (n == 0) return 1;
    if (n == 1) return a[0][0] ? 0 : 1;
    if (!strcmp(a[0], "!")) return !test_expr(a + 1, n - 1) ? 1 : 0;
    if (n == 2) {
        struct stat s; const char *o = a[0], *f = a[1];
        if (!strcmp(o, "-z")) return *f ? 1 : 0;
        if (!strcmp(o, "-n")) return *f ? 0 : 1;
        if (!strcmp(o, "-e")) return stat(f, &s) == 0 ? 0 : 1;
        if (!strcmp(o, "-f")) return stat(f, &s) == 0 && S_ISREG(s.st_mode) ? 0 : 1;
        if (!strcmp(o, "-d")) return stat(f, &s) == 0 && S_ISDIR(s.st_mode) ? 0 : 1;
        if (!strcmp(o, "-r")) return access(f, R_OK) == 0 ? 0 : 1;
        if (!strcmp(o, "-w")) return access(f, W_OK) == 0 ? 0 : 1;
        if (!strcmp(o, "-x")) return access(f, X_OK) == 0 ? 0 : 1;
        if (!strcmp(o, "-s")) return stat(f, &s) == 0 && s.st_size > 0 ? 0 : 1;
        return 2;
    }
    if (n >= 3) {
        const char *x = a[0], *o = a[1], *y = a[2]; long u = atol(x), v = atol(y); int r;
        if (!strcmp(o, "=") || !strcmp(o, "==")) r = !strcmp(x, y);
        else if (!strcmp(o, "!=")) r = strcmp(x, y) != 0;
        else if (!strcmp(o, "-eq")) r = u == v; else if (!strcmp(o, "-ne")) r = u != v;
        else if (!strcmp(o, "-lt")) r = u < v; else if (!strcmp(o, "-le")) r = u <= v;
        else if (!strcmp(o, "-gt")) r = u > v; else if (!strcmp(o, "-ge")) r = u >= v;
        else if (!strcmp(a[1], "-a")) return test_expr(a, 1) == 0 && test_expr(a + 2, n - 2) == 0 ? 0 : 1;
        else if (!strcmp(a[1], "-o")) return test_expr(a, 1) == 0 || test_expr(a + 2, n - 2) == 0 ? 0 : 1;
        else return 2;
        if (n > 3 && !strcmp(a[3], "-a")) return (r && test_expr(a + 4, n - 4) == 0) ? 0 : 1;
        if (n > 3 && !strcmp(a[3], "-o")) return (r || test_expr(a + 4, n - 4) == 0) ? 0 : 1;
        return r ? 0 : 1;
    }
    return 2;
}
