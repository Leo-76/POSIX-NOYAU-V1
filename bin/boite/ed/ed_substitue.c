/* ed : editeur de lignes. Les lignes ne sont jamais modifiees sur place : "u" garde les anciens tableaux. */

struct ed {
    char **l; long n, cap, cur;                 /* lignes 1..n */
    char **ul; long un, ucur; int annulable;
    long marque[26];
    char nom[PATH_MAX], motif[256], rempl[256];
    int modifie, silence, prompt, aide, global;
    const char *erreur, *invite;
    const char *suite;                          /* lignes restantes d'une commande g */
};
static int ed_echec(struct ed *e, const char *m) { e->erreur = m; return -1; }
static void ed_place(struct ed *e, long n)
{
    if (n + 2 <= e->cap) return;
    e->cap = n * 2 + 64;
    e->l = realloc(e->l, e->cap * sizeof *e->l);
    if (!e->l) exit(2);
}
static void ed_insere(struct ed *e, long apres, char *texte)
{
    ed_place(e, e->n + 1);
    memmove(e->l + apres + 2, e->l + apres + 1, (e->n - apres) * sizeof *e->l);
    e->l[apres + 1] = texte; e->n++; e->modifie = 1;
    for (int k = 0; k < 26; k++) if (e->marque[k] > apres) e->marque[k]++;
}
static void ed_efface(struct ed *e, long a, long b)
{
    long k = b - a + 1;
    memmove(e->l + a, e->l + b + 1, (e->n - b) * sizeof *e->l);
    e->n -= k; e->modifie = 1;
    for (int m = 0; m < 26; m++) e->marque[m] = e->marque[m] > b ? e->marque[m] - k : e->marque[m] >= a ? 0 : e->marque[m];
}
static void ed_memorise(struct ed *e)
{
    if (e->global > 1) return;                  /* une seule memoire pour toute une commande g */
    if (e->global) e->global = 2;
    free(e->ul);
    e->ul = malloc((e->n + 1) * sizeof *e->ul);
    if (!e->ul) exit(2);
    if (e->n) memcpy(e->ul, e->l + 1, e->n * sizeof *e->ul);
    e->un = e->n; e->ucur = e->cur; e->annulable = 1;
}
/* copie dans d jusqu'au delimiteur, qui peut etre protege par \ */
static const char *ed_partie(const char *p, char sep, char *d, int max)
{
    int n = 0;
    while (*p && *p != sep && n < max - 2) {
        if (*p == '\\' && p[1]) { if (p[1] != sep) d[n++] = *p; p++; }
        d[n++] = *p++;
    }
    d[n] = 0;
    return *p == sep ? p + 1 : p;
}
static int ed_compile(struct ed *e, const char *m, regex_t *r)
{
    if (*m) { strncpy(e->motif, m, sizeof e->motif - 1); }
    if (!e->motif[0]) return ed_echec(e, "pas de motif precedent");
    if (regcomp(r, e->motif, 0)) return ed_echec(e, "motif incorrect");
    return 0;
}
static long ed_cherche(struct ed *e, const char *m, int sens)
{
    regex_t r; regmatch_t rm;
    if (ed_compile(e, m, &r)) return -1;
    long i = e->cur, trouve = -1;
    for (long k = 0; k < e->n && trouve < 0; k++) {
        i += sens; if (i > e->n) i = 1; else if (i < 1) i = e->n;
        if (!regexec(&r, e->l[i], 1, &rm, 0)) trouve = i;
    }
    regfree(&r);
    return trouve < 0 ? ed_echec(e, "motif introuvable") : trouve;
}
/* une adresse ; rend 0 si aucune, 1 si lue, -1 si erreur */
static int ed_adresse(struct ed *e, const char **s, long *v)
{
    const char *p = *s; int vu = 0; long x = e->cur;
    while (*p == ' ' || *p == '\t') p++;
    if (isdigit(*p)) { char *f; x = strtol(p, &f, 10); p = f; vu = 1; }
    else if (*p == '.') p++, vu = 1;
    else if (*p == '$') x = e->n, p++, vu = 1;
    else if (*p == '\'') {
        if (p[1] < 'a' || p[1] > 'z' || !(x = e->marque[p[1] - 'a'])) return ed_echec(e, "marque absente");
        p += 2; vu = 1;
    } else if (*p == '/' || *p == '?') {
        char m[256]; char sep = *p; p = ed_partie(p + 1, sep, m, sizeof m);
        if ((x = ed_cherche(e, m, sep == '/' ? 1 : -1)) < 0) return -1;
        vu = 1;
    }
    for (;;) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '+' || *p == '-') {
            int signe = *p++ == '+' ? 1 : -1; long k = 1;
            if (isdigit(*p)) { char *f; k = strtol(p, &f, 10); p = f; }
            x += signe * k; vu = 1;
        } else if (vu && isdigit(*p)) { char *f; x += strtol(p, &f, 10); p = f; }
        else break;
    }
    *s = p; *v = x;
    if (vu && (x < 0 || x > e->n)) return ed_echec(e, "adresse hors du texte");
    return vu;
}
static void ed_visible(const char *s)
{
    int col = 0;
    for (; *s; s++) {
        unsigned char c = *s; char t[8];
        const char *o = strchr("\\\a\b\f\r\t\v", c);
        if (o) snprintf(t, sizeof t, "\\%c", "\\abfrtv"[o - "\\\a\b\f\r\t\v"]);
        else if (c == '$') strcpy(t, "\\$");
        else if (c < 32 || c >= 127) snprintf(t, sizeof t, "\\%03o", c);
        else t[0] = c, t[1] = 0;
        if (col + strlen(t) > 71) { puts("\\"); col = 0; }
        fputs(t, stdout); col += strlen(t);
    }
    puts("$");
}
static int ed_montre(struct ed *e, long a, long b, int num, int liste)
{
    if (a < 1 || b < a || b > e->n) return ed_echec(e, "adresse incorrecte");
    for (long i = a; i <= b; i++) {
        if (num) printf("%ld\t", i);
        if (liste) ed_visible(e->l[i]); else puts(e->l[i]);
    }
    e->cur = b;
    return 0;
}
static long ed_lit(struct ed *e, const char *nom, long apres)
{
    long octets = 0, n = 0; char *t = NULL; size_t cap = 0;
    FILE *f = *nom == '!' ? popen(nom + 1, "r") : fopen(nom, "r");
    if (!f) { printf("%s: %s\n", nom, strerror(errno)); return ed_echec(e, "lecture impossible"); }
    while (ligne_de(f, &t, &cap)) { ed_insere(e, apres + n, strdup(t)); n++; octets += strlen(t) + 1; }
    if (*nom == '!') pclose(f); else fclose(f);
    free(t);
    e->cur = apres + n;
    if (!e->silence) printf("%ld\n", octets);
    return n;
}
static int ed_ecrit(struct ed *e, const char *nom, long a, long b, const char *mode)
{
    long octets = 0;
    FILE *f = *nom == '!' ? popen(nom + 1, "w") : fopen(nom, mode);
    if (!f) { printf("%s: %s\n", nom, strerror(errno)); return ed_echec(e, "ecriture impossible"); }
    for (long i = a; i >= 1 && i <= b; i++) { fputs(e->l[i], f); fputc('\n', f); octets += strlen(e->l[i]) + 1; }
    if (*nom == '!' ? pclose(f) < 0 : fclose(f)) return ed_echec(e, "ecriture impossible");
    if (!e->silence) printf("%ld\n", octets);
    return 0;
}
/* la ligne suivante : de la liste d'une commande g, sinon de l'entree */
static int ed_ligne(struct ed *e, char **t, size_t *cap)
{
    if (!e->suite) return ligne_de(stdin, t, cap);
    if (!*e->suite) return 0;
    size_t n = strcspn(e->suite, "\n");
    if (n + 1 > *cap) { *cap = n + 64; *t = realloc(*t, *cap); if (!*t) exit(2); }
    memcpy(*t, e->suite, n); (*t)[n] = 0;
    e->suite += n + (e->suite[n] == '\n');
    return 1;
}
/* saisie jusqu'a une ligne reduite a un point */
static void ed_saisie(struct ed *e, long apres)
{
    char *t = NULL; size_t cap = 0;
    e->cur = apres;
    while (ed_ligne(e, &t, &cap) && strcmp(t, ".")) { ed_insere(e, e->cur, strdup(t)); e->cur++; }
    free(t);
}
static int ed_substitue(struct ed *e, long a, long b, const char **s)
{
    const char *p = *s; char sep = *p, m[256], r[256]; int global = 0, quel = 1, aff = 0;
    if (!sep || sep == ' ') return ed_echec(e, "delimiteur manquant");
    p = ed_partie(p + 1, sep, m, sizeof m);
    int n = 0, ferme_ = 0;
    while (*p && n < (int)sizeof r - 2) {
        if (*p == sep) { ferme_ = 1; p++; break; }
        if (*p == '\\' && p[1]) { if (p[1] != sep) r[n++] = *p; p++; }
        r[n++] = *p++;
    }
    r[n] = 0;
    if (!ferme_) aff = 'p';
    for (; *p; p++) {
        if (*p == 'g') global = 1;
        else if (isdigit(*p)) { char *f; quel = strtol(p, &f, 10); p = f - 1; }
        else if (*p == 'p' || *p == 'n' || *p == 'l') aff = *p;
        else return ed_echec(e, "option de substitution inconnue");
    }
    *s = p;
    if (strcmp(r, "%")) strcpy(e->rempl, r);
    regex_t re; regmatch_t g[10];
    if (ed_compile(e, m, &re)) return -1;
    long dernier = 0;
    ed_memorise(e);
    for (long i = a; i <= b; i++) {
        char *d = NULL; size_t dn = 0, dc = 0; const char *q = e->l[i]; int vu = 0, fait = 0;
        ajoute_c(&d, &dn, &dc, "", 0);
        while (!regexec(&re, q, 10, g, q == e->l[i] ? 0 : REG_NOTBOL)) {
            vu++;
            ajoute_c(&d, &dn, &dc, q, g[0].rm_so);
            if (global ? vu >= quel : vu == quel) {
                fait = 1;
                for (const char *t = e->rempl; *t; t++) {
                    int k = -1;
                    if (*t == '&') k = 0;
                    else if (*t == '\\' && t[1] >= '1' && t[1] <= '9') k = *++t - '0';
                    else if (*t == '\\' && t[1]) t++;
                    if (k < 0) ajoute_c(&d, &dn, &dc, t, 1);
                    else if (g[k].rm_so >= 0) ajoute_c(&d, &dn, &dc, q + g[k].rm_so, g[k].rm_eo - g[k].rm_so);
                }
            } else ajoute_c(&d, &dn, &dc, q + g[0].rm_so, g[0].rm_eo - g[0].rm_so);
            if (g[0].rm_eo == g[0].rm_so) {
                if (!q[g[0].rm_eo]) { q += g[0].rm_eo; break; }
                ajoute_c(&d, &dn, &dc, q + g[0].rm_eo, 1); q += g[0].rm_eo + 1;
            } else q += g[0].rm_eo;
            if (!*q || (!global && vu >= quel) || e->motif[0] == '^') break;
        }
        if (!fait) { free(d); continue; }
        ajoute_c(&d, &dn, &dc, q, strlen(q));
        /* un saut de ligne dans le remplacement coupe la ligne */
        char *nl = strchr(d, '\n');
        if (nl) *nl = 0;
        e->l[i] = d; e->modifie = 1;
        while (nl) { char *x = nl + 1; nl = strchr(x, '\n'); if (nl) *nl = 0; ed_insere(e, i, x); i++; b++; }
        dernier = i;
    }
    regfree(&re);
    if (!dernier) return ed_echec(e, "aucune substitution");
    e->cur = dernier;
    if (aff) return ed_montre(e, dernier, dernier, aff == 'n', aff == 'l');
    return 0;
}
