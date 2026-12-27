/* ---------- expr ---------- */
static char **ex_v; static int ex_n, ex_i, ex_err;
static char *ex_nombre(long v) { char *s = malloc(24); snprintf(s, 24, "%ld", v); return s; }
static int ex_entier(const char *s, long *v) { char *f; *v = strtol(s, &f, 10); return *s && !*f; }
static int ex_vrai(const char *s) { long v; return *s && !(ex_entier(s, &v) && !v); }
static const char *ex_ou(int niveau);
static const char *ex_primaire(void)
{
    if (ex_i >= ex_n) { ex_err = 1; return "0"; }
    if (!strcmp(ex_v[ex_i], "(")) { ex_i++; const char *r = ex_ou(0); if (ex_i < ex_n && !strcmp(ex_v[ex_i], ")")) ex_i++; else ex_err = 1; return r; }
    return ex_v[ex_i++];
}
static const char *ex_motif(void)
{
    const char *a = ex_primaire();
    while (ex_i < ex_n && !strcmp(ex_v[ex_i], ":")) {
        ex_i++;
        const char *b = ex_primaire();
        regex_t r; regmatch_t m[2];
        if (regcomp(&r, b, 0)) { ex_err = 1; return "0"; }
        int ok = !regexec(&r, a, 2, m, 0) && m[0].rm_so == 0;
        if (r.re_nsub) {
            if (ok && m[1].rm_so >= 0) { char *s = calloc(1, m[1].rm_eo - m[1].rm_so + 1); memcpy(s, a + m[1].rm_so, m[1].rm_eo - m[1].rm_so); a = s; } else a = "";
        } else a = ex_nombre(ok ? m[0].rm_eo : 0);
    }
    return a;
}
static const char *ex_ou(int niveau)
{
    static const char *const ops[5][7] = { { "|" }, { "&" }, { "=", "!=", "<", "<=", ">", ">=" }, { "+", "-" }, { "*", "/", "%" } };
    if (niveau == 5) return ex_motif();
    const char *a = ex_ou(niveau + 1);
    while (ex_i < ex_n) {
        int k = 0;
        while (ops[niveau][k] && strcmp(ex_v[ex_i], ops[niveau][k])) k++;
        if (!ops[niveau][k]) break;
        ex_i++;
        const char *b = ex_ou(niveau + 1), *o = ops[niveau][k];
        long x, y;
        if (niveau == 0) a = ex_vrai(a) ? a : ex_vrai(b) ? b : "0";
        else if (niveau == 1) a = ex_vrai(a) && ex_vrai(b) ? a : "0";
        else if (niveau == 2) {
            int c = ex_entier(a, &x) && ex_entier(b, &y) ? (x > y) - (x < y) : strcmp(a, b);
            int r = o[0] == '=' ? !c : o[0] == '!' ? c != 0 : o[0] == '<' ? (o[1] ? c <= 0 : c < 0) : (o[1] ? c >= 0 : c > 0);
            a = r ? "1" : "0";
        } else if (!ex_entier(a, &x) || !ex_entier(b, &y) || ((*o == '/' || *o == '%') && !y)) { ex_err = 1; a = "0"; }
        else a = ex_nombre(*o == '+' ? x + y : *o == '-' ? x - y : *o == '*' ? x * y : *o == '/' ? x / y : x % y);
    }
    return a;
}
static int fait_expr(int ac, char **av)
{
    ex_v = av + 1; ex_n = ac - 1;
    const char *r = ex_ou(0);
    if (ex_err || ex_i != ex_n) { dprintf(2, "expr: expression incorrecte\n"); return 2; }
    puts(r);
    return !ex_vrai(r);
}
