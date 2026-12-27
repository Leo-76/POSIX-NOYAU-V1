static int est_builtin(const char *n)
{
    static const char *l[] = { "cd", "pwd", "exit", "export", "unset", "set", "shift", "read", "echo", "test", "[", "true", "false", ":", ".", "source", "eval", "wait", "type", "history", "break", "continue", "return", NULL };
    for (int i = 0; l[i]; i++) if (!strcmp(n, l[i])) return 1;
    return 0;
}
static int builtin(char **a, int n)
{
    const char *c = a[0];
    if (!strcmp(c, "true") || !strcmp(c, ":")) return 0;
    if (!strcmp(c, "false")) return 1;
    if (!strcmp(c, "echo")) {
        int i = 1, nl = 1; if (n > 1 && !strcmp(a[1], "-n")) { nl = 0; i = 2; }
        for (; i < n; i++) { if (i > (nl ? 1 : 2)) putchar(' '); fputs(a[i], stdout); }
        if (nl) putchar('\n'); fflush(stdout); return 0;
    }
    if (!strcmp(c, "pwd")) { char b[4096]; if (getcwd(b, sizeof b)) { puts(b); fflush(stdout); return 0; } return 1; }
    if (!strcmp(c, "cd")) {
        const char *d = n > 1 ? a[1] : get_var("HOME"); int aff = 0;
        if (d && !strcmp(d, "-")) { d = get_var("OLDPWD"); aff = 1; }
        if (!d) { fprintf(stderr, "psh: cd: HOME non defini\n"); return 1; }
        char avant[4096]; if (!getcwd(avant, sizeof avant)) avant[0] = 0;
        if (chdir(d) < 0) { fprintf(stderr, "psh: cd: %s: %s\n", d, strerror(errno)); return 1; }
        char apres[4096]; if (getcwd(apres, sizeof apres)) set_var("PWD", apres);
        set_var("OLDPWD", avant); if (aff) puts(apres); fflush(stdout); return 0;
    }
    if (!strcmp(c, "exit")) { fflush(stdout); if (en_enfant) _exit(n > 1 ? atoi(a[1]) : statut); exit(n > 1 ? atoi(a[1]) : statut); }
    if (!strcmp(c, "export")) { for (int i = 1; i < n; i++) { char *eq = strchr(a[i], '='); if (eq) { *eq = 0; set_var(a[i], eq + 1); } exporte_var(a[i]); } return 0; }
    if (!strcmp(c, "unset")) { for (int i = 1; i < n; i++) unset_var(a[i]); return 0; }
    if (!strcmp(c, "shift")) { int k = n > 1 ? atoi(a[1]) : 1; if (k > pos_n) return 1; pos_args += k; pos_n -= k; return 0; }
    if (!strcmp(c, "set")) {
        if (n == 3 && !strcmp(a[2], "v7") && (!strcmp(a[1], "-o") || !strcmp(a[1], "+o"))) { mode_v7 = a[1][0] == '-'; return 0; }
        if (n == 1) { for (struct var *v = vars; v; v = v->suiv) printf("%s=%s\n", v->nom, v->val); fflush(stdout); return 0; }
        int i = (n > 1 && !strcmp(a[1], "--")) ? 2 : 1;
        char **nv = calloc((size_t)(n - i + 1), sizeof *nv); for (int k = i; k < n; k++) nv[k - i] = strdup(a[k]);
        pos_args = nv; pos_n = n - i; return 0;
    }
    if (!strcmp(c, "read")) {
        char buf[4096]; size_t l = 0; int ch, eof = 0;
        for (;;) { unsigned char o; ssize_t k = read(0, &o, 1); if (k < 0 && errno == EINTR) continue; if (k <= 0) { ch = EOF; break; } ch = o; if (ch == '\n') break; if (l < sizeof buf - 1) buf[l++] = (char)ch; }
        if (ch == EOF) eof = 1; buf[l] = 0;
        int first = (n > 1 && !strcmp(a[1], "-r")) ? 2 : 1; char *p = buf;
        for (int i = first; i < n; i++) {
            while (*p == ' ' || *p == '\t') p++;
            if (i == n - 1) { set_var(a[i], p); break; }
            char *e = p; while (*e && *e != ' ' && *e != '\t') e++;
            char sv = *e; *e = 0; set_var(a[i], p); if (sv) { *e = sv; p = e; } else p = e;
        }
        return eof && l == 0 ? 1 : 0;
    }
    if (!strcmp(c, "test")) return test_expr(a + 1, n - 1);
    if (!strcmp(c, "[")) { if (n < 2 || strcmp(a[n - 1], "]")) { fprintf(stderr, "psh: [: ] manquant\n"); return 2; } return test_expr(a + 1, n - 2); }
    if (!strcmp(c, ".") || !strcmp(c, "source")) {
        if (n < 2) return 2; FILE *f = fopen(a[1], "r"); if (!f) { fprintf(stderr, "psh: %s: %s\n", a[1], strerror(errno)); return 1; }
        size_t cap = 1024, l = 0; char *s = malloc(cap); size_t r; while ((r = fread(s + l, 1, cap - l - 1, f)) > 0) { l += r; if (cap - l < 512) { cap *= 2; s = realloc(s, cap); } }
        s[l] = 0; fclose(f); int st = parse_et_lance(s, 0); free(s); return st;
    }
    if (!strcmp(c, "eval")) { size_t l = 1; for (int i = 1; i < n; i++) l += strlen(a[i]) + 1; char *s = calloc(1, l); for (int i = 1; i < n; i++) { if (i > 1) strcat(s, " "); strcat(s, a[i]); } int st = parse_et_lance(s, 0); free(s); return st; }
    if (!strcmp(c, "wait")) { int st; while (wait(&st) > 0) ; return 0; }
    if (!strcmp(c, "history")) {
        if (n > 1 && !strcmp(a[1], "-c")) { for (int i = 0; i < hist_n; i++) free(hist[i]); hist_n = 0; return 0; }
        for (int i = 0; i < hist_n; i++) printf("%5d  %s\n", i + 1, hist[i]);
        fflush(stdout); return 0;
    }
    if (!strcmp(c, "type")) { for (int i = 1; i < n; i++) printf("%s est %s\n", a[i], est_builtin(a[i]) ? "une commande interne" : "une commande externe"); fflush(stdout); return 0; }
    if (!strcmp(c, "break")) { boucle_stop = n > 1 ? atoi(a[1]) : 1; return 0; }
    if (!strcmp(c, "continue")) { boucle_cont = n > 1 ? atoi(a[1]) : 1; return 0; }
    if (!strcmp(c, "return")) { retour_flag = 1; return n > 1 ? atoi(a[1]) : statut; }
    return 127;
}
