/* ---------------- expansion ---------------- */
struct champ { char *s; char *q; size_t n; int a_quote; };       /* q[i] = 1 : caractere protege (pas de decoupe ni glob) */
struct champs { struct champ *v; int n; };
static void ch_add(struct champ *c, char ch, int q) { c->s = realloc(c->s, c->n + 2); c->q = realloc(c->q, c->n + 2); c->s[c->n] = ch; c->q[c->n] = (char)q; c->n++; c->s[c->n] = 0; }
static void fin_champ(struct champs *r, struct champ *c) { r->v = realloc(r->v, sizeof *r->v * (size_t)(r->n + 1)); r->v[r->n++] = *c; memset(c, 0, sizeof *c); }
static int run_node(struct node *n);
char *expanse_un(const char *, size_t *);
static char *capture(const char *cmd);
static long arith(const char **p);

static void ajoute_texte(struct champs *r, struct champ *c, const char *t, int quote)
{
    for (; *t; t++) {
        if (!quote && (*t == ' ' || *t == '\t' || *t == '\n')) { if (c->n || c->a_quote) fin_champ(r, c); }
        else ch_add(c, *t, quote);
    }
}
static long a_prim(const char **p)
{
    while (**p == ' ') (*p)++;
    if (**p == '(') { (*p)++; long v = arith(p); while (**p == ' ') (*p)++; if (**p == ')') (*p)++; return v; }
    if (**p == '-') { (*p)++; return -a_prim(p); }
    if (**p == '+') { (*p)++; return a_prim(p); }
    if (isdigit((unsigned char)**p)) return strtol(*p, (char **)p, 0);
    char nom[64]; int i = 0; if (**p == '$') (*p)++;
    while ((isalnum((unsigned char)**p) || **p == '_') && i < 63) nom[i++] = *(*p)++;
    nom[i] = 0; char *v = get_var(nom); return v ? strtol(v, NULL, 0) : 0;
}
static long a_mul(const char **p)
{
    long v = a_prim(p);
    for (;;) { while (**p == ' ') (*p)++; char c = **p; if (c != '*' && c != '/' && c != '%') return v; (*p)++; long w = a_prim(p); v = c == '*' ? v * w : !w ? 0 : c == '/' ? v / w : v % w; }
}
static long a_add(const char **p)
{
    long v = a_mul(p);
    for (;;) { while (**p == ' ') (*p)++; char c = **p; if (c != '+' && c != '-') return v; (*p)++; long w = a_mul(p); v = c == '+' ? v + w : v - w; }
}
static long arith(const char **p)
{
    long v = a_add(p);
    for (;;) {
        while (**p == ' ') (*p)++;
        const char *s = *p; int op = 0;
        if (s[0] == '=' && s[1] == '=') op = 1; else if (s[0] == '!' && s[1] == '=') op = 2; else if (s[0] == '<' && s[1] == '=') op = 3;
        else if (s[0] == '>' && s[1] == '=') op = 4; else if (s[0] == '<') op = 5; else if (s[0] == '>') op = 6; else return v;
        *p += (op <= 4) ? 2 : 1; long w = a_add(p);
        v = op == 1 ? v == w : op == 2 ? v != w : op == 3 ? v <= w : op == 4 ? v >= w : op == 5 ? v < w : v > w;
    }
}
static const char *valeur_special(const char *nom, char *tmp)
{
    if (!strcmp(nom, "?")) { snprintf(tmp, 32, "%d", statut); return tmp; }
    if (!strcmp(nom, "$")) { snprintf(tmp, 32, "%d", (int)pid_shell); return tmp; }
    if (!strcmp(nom, "!")) { snprintf(tmp, 32, "%d", dernier_bg); return tmp; }
    if (!strcmp(nom, "#")) { snprintf(tmp, 32, "%d", pos_n); return tmp; }
    if (!strcmp(nom, "0")) return nom_shell;
    if (isdigit((unsigned char)nom[0]) && !nom[1]) { int i = nom[0] - '0'; return i <= pos_n ? pos_args[i - 1] : NULL; }
    return get_var(nom);
}
/* developpe un mot brut en champs */
static void expanse(const char *m, struct champs *r)
{
    struct champ c = { 0 };
    if (m[0] == '~' && (m[1] == '/' || !m[1])) { char *h = get_var("HOME"); if (h) { ajoute_texte(r, &c, h, 1); m++; } }
    for (const char *p = m; *p; ) {
        if (*p == '\\' && p[1]) { ch_add(&c, p[1], 1); c.a_quote = 1; p += 2; continue; }
        if (*p == '\'') { c.a_quote = 1; p++; while (*p && *p != '\'') ch_add(&c, *p++, 1); if (*p) p++; continue; }
        if (*p == '"') {
            c.a_quote = 1; p++;
            while (*p && *p != '"') {
                if (*p == '\\' && strchr("$`\"\\", p[1]) && p[1]) { ch_add(&c, p[1], 1); p += 2; continue; }
                if (*p == '$' || *p == '`') {
                    if (*p == '$' && p[1] == '@' ) { p += 2; for (int i = 0; i < pos_n; i++) { if (i) fin_champ(r, &c), c.a_quote = 1; ajoute_texte(r, &c, pos_args[i], 1); } continue; }
                    struct champs tmp = { 0 }; struct champ vide = { 0 }; (void)tmp; (void)vide;
                    /* expansion entre guillemets : texte protege */
                    const char *q = p; char *txt = NULL; size_t used = 0;
                    extern char *expanse_un(const char *, size_t *); txt = expanse_un(q, &used); p += used; if (txt) { ajoute_texte(r, &c, txt, 1); free(txt); }
                    continue;
                }
                ch_add(&c, *p++, 1);
            }
            if (*p) p++;
            continue;
        }
        if (*p == '$' || *p == '`') {
            if (*p == '$' && (p[1] == '@' || p[1] == '*')) { p += 2; for (int i = 0; i < pos_n; i++) { if (i) { if (c.n || c.a_quote) fin_champ(r, &c); } ajoute_texte(r, &c, pos_args[i], 0); } continue; }
            extern char *expanse_un(const char *, size_t *); size_t used = 0; char *txt = expanse_un(p, &used);
            if (used == 0) { ch_add(&c, *p++, 0); continue; }
            p += used; if (txt) { ajoute_texte(r, &c, txt, 0); free(txt); }
            continue;
        }
        ch_add(&c, *p++, 0);
    }
    if (c.n || c.a_quote) fin_champ(r, &c);
}
