static int mot_parametre;       /* on developpe le mot de ${x:-mot} */
static int tilde_affectation;   /* "~" apres ":" dans une affectation */
static void developpe_mot(const char *p, struct champ *c, int guill)
{
    int avant = mot_parametre;
    mot_parametre = !guill;
    developpe(p, c, guill, 0);
    mot_parametre = avant;
}
static void substitue_commande(const char *cmd, struct champ *c, int guill)
{
    int t[2];
    nsubst++;
    if (pipe(t)) { perror("pipe"); return; }
    pid_t p = fork();
    if (p == 0) {
        close(t[0]); dup2(t[1], 1); if (t[1] != 1) close(t[1]);
        sous_shell = 1; interactif = 0; pieges[0] = 0; mot_parametre = tilde_affectation = 0;
        execute_texte(cmd);
        quitte(statut);
    }
    close(t[1]);
    struct tampon r = { 0 }; char b[512]; ssize_t n;
    ajoute_s(&r, "");
    while ((n = read(t[0], b, sizeof b)) > 0 || (n < 0 && errno == EINTR)) for (ssize_t i = 0; i < n; i++) if (b[i]) ajoute(&r, b[i]);
    close(t[0]);
    int st = 0;
    while (p > 0 && waitpid(p, &st, 0) < 0 && errno == EINTR) { }
    statut = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
    while (r.n && r.s[r.n - 1] == '\n') r.s[--r.n] = 0;
    met_s(c, r.s, guill ? CITE : DECOUPE);
    free(r.s);
}
/* valeur d'un parametre ; NULL s'il n'est pas defini */
static const char *parametre(const char *nom, char *num)
{
    if (isdigit(*nom)) { int i = atoi(nom); return i == 0 ? nom0 : i <= nparams ? params[i - 1] : NULL; }
    if (!nom[1] && strchr("?$#!-", *nom)) {
        if (*nom == '-') { snprintf(num, 24, "%s%s%s%s%s%s%s", interactif ? "i" : "", opt_e ? "e" : "", opt_x ? "x" : "", opt_u ? "u" : "", opt_b ? "b" : "", opt_h ? "h" : "", opt_m ? "m" : ""); return num; }
        if (*nom == '!' && !dernier_fond) return NULL;
        snprintf(num, 24, "%d", *nom == '?' ? statut : *nom == '$' ? (int)shell_pid : *nom == '#' ? nparams : (int)dernier_fond);
        return num;
    }
    return lit_var(nom);
}
static void tous(struct champ *c, int etoile, int guill)
{
    const char *ifs = lit_var("IFS");
    for (int i = 0; i < nparams; i++) {
        if (i) {
            if (guill && etoile) { if (!ifs || *ifs) met(c, ifs ? *ifs : ' ', CITE); }
            else met(c, ' ', COUPURE);
        }
        met_s(c, params[i], guill ? CITE : DECOUPE);
    }
    if (guill && !etoile && !nparams) c->vide_cite = -1;
}
/* s pointe apres le guillemet ouvrant, ou sur la ( ou { d'une substitution : rend la fermeture (ou la fin) */
static const char *fin_substitution(const char *s);
static const char *fin_guillemets(const char *f)
{
    while (*f && *f != '"') {
        if (*f == '\\' && f[1]) f += 2;
        else if (*f == '$' && (f[1] == '(' || f[1] == '{')) { f = fin_substitution(f + 1); if (*f) f++; }
        else if (*f == '`') { for (f++; *f && *f != '`'; f++) if (*f == '\\' && f[1]) f++; if (*f) f++; }
        else f++;
    }
    return f;
}
static const char *fin_substitution(const char *s)
{
    char ouvre = *s, ferme = ouvre == '(' ? ')' : '}';
    struct mots_case mc = { { 0 }, 0, 0, 0 };
    char fin_doc[64] = "";
    int sans_tab = 0, arith = ouvre == '(' && s[1] == '(';
    int prof = 1;
    const char *f = s + 1;
    for (; *f; f++) {
        if (ouvre == '(' && !arith && f[0] == '<' && f[1] == '<') { f = mot_de_fin(f + 2, fin_doc, sizeof fin_doc, &sans_tab) - 1; continue; }
        if (*f == '\n' && *fin_doc) {                  /* saute le corps du document */
            size_t n = strlen(fin_doc);
            const char *l = f + 1;
            while (*l) {
                const char *d = l + (sans_tab ? strspn(l, "\t") : 0), *nl = strchr(l, '\n');
                if (!strncmp(d, fin_doc, n) && (!d[n] || d[n] == '\n')) { f = d + n - 1; break; }
                if (!nl) { f = l + strlen(l) - 1; break; }
                l = nl + 1;
            }
            *fin_doc = 0;
            suit_case(&mc, '\n');
            continue;
        }
        if (*f == '\\' && f[1]) { f++; continue; }
        if (*f == '"') { f = fin_guillemets(f + 1); if (!*f) break; continue; }
        if (*f == '\'' || *f == '`') { char q = *f; for (f++; *f && *f != q; f++) if (q == '`' && *f == '\\' && f[1]) f++; if (!*f) break; continue; }
        if (*f == ouvre) prof++;
        else if (*f == ferme) { suit_case(&mc, *f); if (!(ouvre == '(' && prof == 1 && mc.prof) && !--prof) break; }
        if (*f != ferme) suit_case(&mc, *f);
    }
    return f;
}
/* s pointe apres le $ ; renvoie la suite */
static const char *dollar(const char *s, struct champ *c, int guill)
{
    char num[24], nom[64]; int k = 0;
    int d = guill ? CITE : DECOUPE;
    if (s[0] == '(' && s[1] == '(') {
        const char *f = s + 2; int prof = 0;
        while (*f && !(prof == 0 && f[0] == ')' && f[1] == ')')) { prof += *f == '(' ? 1 : *f == ')' ? -1 : 0; f++; }
        if (*f) {
            char *x = copie(s + 2, f - s - 2), *y = simple(x); const char *p = y; int err = 0;
            long v = arith_expr(&p, 0, &err); blancs(&p);
            if (err || *p) { dprintf(2, "sh: expression arithmetique incorrecte : %s\n", y); statut = 2; if (!interactif) quitte(2); }
            snprintf(num, sizeof num, "%ld", v); met_s(c, num, d);
            free(x); free(y);
            return f + 2;
        }
    }
    if (*s == '(' || *s == '{') {
        char ouvre = *s;
        const char *f;
        f = fin_substitution(s);
        char *x = copie(s + 1, f - s - 1);
        const char *suite = *f ? f + 1 : f;
        if (ouvre == '(') { substitue_commande(x, c, guill); free(x); return suite; }
        const char *p = x; int longueur = 0;
        if (*p == '#' && p[1]) longueur = 1, p++;
        if (isdigit(*p)) while (isdigit(*p) && k < 63) nom[k++] = *p++;
        else if (strchr("?$#!-@*", *p) && *p) nom[k++] = *p++;
        else while ((isalnum(*p) || *p == '_') && k < 63) nom[k++] = *p++;
        nom[k] = 0;
        const char *v = parametre(nom, num);
        if (longueur) { char l[24]; snprintf(l, sizeof l, "%ld", (long)(*nom == '@' || *nom == '*' ? nparams : v ? strlen(v) : 0)); met_s(c, l, d); }
        else if (!*p) {
            if (*nom == '@' || *nom == '*') tous(c, *nom == '*', guill);
            else if (!v && opt_u) { dprintf(2, "sh: %s : variable non definie\n", nom); quitte(2); }
            else met_s(c, v, d);
        } else {
            int deux = *p == ':'; if (deux) p++;
            char op = *p; if (op) p++;
            int absent = !v || (deux && !*v);
            if (op == '-') { if (absent) developpe_mot(p, c, guill); else met_s(c, v, d); }
            else if (op == '+') { if (!absent) developpe_mot(p, c, guill); }
            else if (op == '=') {
                if (absent) { char *w = simple(p); pose_var(nom, w, 0); met_s(c, w, d); free(w); } else met_s(c, v, d);
            } else if (op == '?') {
                if (absent) { char *w = simple(p); dprintf(2, "sh: %s : %s\n", nom, *w ? w : "parametre absent"); free(w); statut = 2; if (!interactif) quitte(2); }
                else met_s(c, v, d);
            } else if (op == '#' || op == '%') {
                int longue = *p == op; if (longue) p++;
                char *m = motif(p), *w = copie(v ? v : "", v ? strlen(v) : 0);
                size_t n = strlen(w);
                if (op == '#') {
                    size_t pris = 0;
                    for (size_t j = 0; j <= n; j++) {
                        size_t i = longue ? n - j : j;
                        char garde = w[i]; w[i] = 0;
                        int ok = !fnmatch(m, w, 0); w[i] = garde;
                        if (ok) { pris = i; break; }
                    }
                    met_s(c, w + pris, d);
                } else {
                    size_t coupe = n;
                    for (size_t j = 0; j <= n; j++) {
                        size_t i = longue ? j : n - j;
                        if (!fnmatch(m, w + i, 0)) { coupe = i; break; }
                    }
                    w[coupe] = 0; met_s(c, w, d);
                }
                free(m); free(w);
            } else { dprintf(2, "sh: substitution incorrecte\n"); statut = 2; }
        }
        free(x);
        return suite;
    }
    if (*s == '@' || *s == '*') { tous(c, *s == '*', guill); return s + 1; }
    if (isdigit(*s) || (*s && strchr("?$#!-", *s))) nom[k++] = *s++;
    else while ((isalnum(*s) || *s == '_') && k < 63) nom[k++] = *s++;
    nom[k] = 0;
    if (!k) { met(c, '$', d & CITE); return s; }
    const char *v = parametre(nom, num);
    if (!v && opt_u) { dprintf(2, "sh: %s : variable non definie\n", nom); quitte(2); }
    met_s(c, v, d);
    return s;
}
