/* ed : editeur de lignes. Les lignes ne sont jamais modifiees sur place : "u" garde les anciens tableaux. */

struct ed {
    char **l; long n, cap, cur;                 /* lignes 1..n */
    char **ul; long un, ucur; int annulable;
    long marque[26];
    char nom[PATH_MAX], motif[256], rempl[256];
    int modifie, silence, prompt, aide, global;
    const char *erreur, *invite;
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
    FILE *f = fopen(nom, "r");
    if (!f) { printf("%s: %s\n", nom, strerror(errno)); return ed_echec(e, "lecture impossible"); }
    while (ligne_de(f, &t, &cap)) { ed_insere(e, apres + n, strdup(t)); n++; octets += strlen(t) + 1; }
    fclose(f); free(t);
    e->cur = apres + n;
    if (!e->silence) printf("%ld\n", octets);
    return n;
}
static int ed_ecrit(struct ed *e, const char *nom, long a, long b, const char *mode)
{
    long octets = 0;
    FILE *f = fopen(nom, mode);
    if (!f) { printf("%s: %s\n", nom, strerror(errno)); return ed_echec(e, "ecriture impossible"); }
    for (long i = a; i >= 1 && i <= b; i++) { fputs(e->l[i], f); fputc('\n', f); octets += strlen(e->l[i]) + 1; }
    if (fclose(f)) return ed_echec(e, "ecriture impossible");
    if (!e->silence) printf("%ld\n", octets);
    return 0;
}
/* saisie jusqu'a une ligne reduite a un point */
static void ed_saisie(struct ed *e, long apres)
{
    char *t = NULL; size_t cap = 0;
    e->cur = apres;
    while (ligne_de(stdin, &t, &cap) && strcmp(t, ".")) { ed_insere(e, e->cur, strdup(t)); e->cur++; }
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
/* execute une commande ; rend 1 pour quitter, -1 en cas d'erreur */
static int ed_commande(struct ed *e, const char *p)
{
    long a = e->cur, b = e->cur, x; int nb = 0, r;
    while (*p == ' ') p++;
    if (*p == ',' || *p == '%') a = 1, b = e->n, nb = 2, p++;
    else if (*p == ';') a = e->cur, b = e->n, nb = 2, p++;
    else if ((r = ed_adresse(e, &p, &x))) { if (r < 0) return -1; a = b = x; nb = 1; }
    while (*p == ',' || *p == ';') {
        if (*p++ == ';') e->cur = b;
        if ((r = ed_adresse(e, &p, &x)) < 0) return -1;
        a = nb ? b : 1; b = r ? x : nb ? b : e->n; nb = 2;
    }
    while (*p == ' ') p++;
    char c = *p ? *p++ : 0;
    if (a > b) return ed_echec(e, "intervalle inverse");

    if (c == 'g' || c == 'v') {
        if (e->global) return ed_echec(e, "g imbrique");
        if (!nb) a = 1, b = e->n;
        char sep = *p, m[256];
        if (!sep || sep == ' ') return ed_echec(e, "delimiteur manquant");
        p = ed_partie(p + 1, sep, m, sizeof m);
        regex_t re; regmatch_t rm;
        if (ed_compile(e, m, &re)) return -1;
        /* les lignes choisies sont reperees par leur adresse memoire, qui survit aux deplacements */
        long k = 0; char **choisies = malloc((e->n + 1) * sizeof *choisies);
        for (long i = a; i >= 1 && i <= b; i++) if (!regexec(&re, e->l[i], 1, &rm, 0) == (c == 'g')) choisies[k++] = e->l[i];
        regfree(&re);
        e->global = 1; r = 0;
        for (long j = 0; j < k && r >= 0; j++) {
            long i = 1; while (i <= e->n && e->l[i] != choisies[j]) i++;
            if (i > e->n) continue;
            e->cur = i;
            r = ed_commande(e, *p ? p : "p");
        }
        free(choisies); e->global = 0;
        return r;
    }
    if (c == 'a' || c == 'i' || c == 'c') {
        if (c == 'c' && a < 1) a = 1;
        ed_memorise(e);
        if (c == 'c') { if (e->n) ed_efface(e, a, b); ed_saisie(e, e->n ? a - 1 : 0); }
        else ed_saisie(e, c == 'i' && b ? b - 1 : b);
        return 0;
    }
    if (c == 's') {
        if (!a) return ed_echec(e, "adresse incorrecte");
        return ed_substitue(e, a, b, &p);
    }
    /* suffixes d'affichage */
    if (c && strchr("djlmnptku", c)) {
        if (c == 'k') {
            if (*p < 'a' || *p > 'z' || !b) return ed_echec(e, "marque incorrecte");
            e->marque[*p - 'a'] = b;
            return 0;
        }
    }
    if (c == 'p' || c == 'n' || c == 'l') {
        int num = c == 'n', liste = c == 'l';
        for (; *p == 'p' || *p == 'n' || *p == 'l'; p++) num |= *p == 'n', liste |= *p == 'l';
        return ed_montre(e, a, b, num, liste);
    }
    if (c == 'd') {
        if (!a) return ed_echec(e, "adresse incorrecte");
        ed_memorise(e); ed_efface(e, a, b);
        e->cur = a <= e->n ? a : e->n;
    } else if (c == 'j') {
        if (nb < 2) a = b, b = b + 1;
        if (a < 1 || b > e->n) return ed_echec(e, "adresse incorrecte");
        if (a < b) {
            size_t l = 1; for (long i = a; i <= b; i++) l += strlen(e->l[i]);
            char *t = malloc(l), *d = t;
            for (long i = a; i <= b; i++) { strcpy(d, e->l[i]); d += strlen(d); }
            ed_memorise(e); ed_efface(e, a, b); ed_insere(e, a - 1, t); e->cur = a;
        }
    } else if (c == 'm' || c == 't') {
        if ((r = ed_adresse(e, &p, &x)) <= 0 || !a) return ed_echec(e, "destination incorrecte");
        if (c == 'm' && x >= a && x < b) return ed_echec(e, "destination dans l'intervalle");
        long k = b - a + 1; char **t = malloc(k * sizeof *t);
        memcpy(t, e->l + a, k * sizeof *t);
        ed_memorise(e);
        if (c == 'm') { ed_efface(e, a, b); if (x >= b) x -= k; }
        for (long i = 0; i < k; i++) ed_insere(e, x + i, t[i]);
        e->cur = x + k; free(t);
    } else if (c == 'u') {
        if (!e->annulable) return ed_echec(e, "rien a annuler");
        char **v = e->ul; long n = e->un, cur = e->ucur;
        e->ul = NULL; int g = e->global; e->global = 0; ed_memorise(e); e->global = g;
        ed_place(e, n);
        if (n) memcpy(e->l + 1, v, n * sizeof *v);
        e->n = n; e->cur = cur; e->modifie = 1; free(v);
    } else if (c == '=') {
        printf("%ld\n", nb ? b : e->n);
    } else if (c == 'e' || c == 'E' || c == 'f' || c == 'r' || c == 'w') {
        int ajoute_ = c == 'w' && *p == 'q';
        if (ajoute_) p++;
        while (*p == ' ') p++;
        if (c == 'f') {
            if (*p) strncpy(e->nom, p, sizeof e->nom - 1);
            puts(e->nom);
            return 0;
        }
        if (*p == '!') return ed_echec(e, "commande shell non prise en charge");
        const char *nom = *p ? p : e->nom;
        if (!*nom) return ed_echec(e, "pas de nom de fichier");
        if (*p && (!e->nom[0] || c == 'e' || c == 'E')) strncpy(e->nom, p, sizeof e->nom - 1);
        if (c == 'r') { ed_memorise(e); return ed_lit(e, nom, nb ? b : e->n) < 0 ? -1 : 0; }
        if (c == 'w') {
            if (!nb) a = 1, b = e->n;
            if (ed_ecrit(e, nom, a, b, "w")) return -1;
            if (a <= 1 && b == e->n) e->modifie = 0;
            return ajoute_;
        }
        if (c == 'e' && e->modifie) { e->modifie = 0; return ed_echec(e, "texte modifie non ecrit"); }
        e->n = 0; e->cur = 0; e->annulable = 0; memset(e->marque, 0, sizeof e->marque);
        long lu = ed_lit(e, e->nom, 0);
        e->modifie = 0;
        return lu < 0 ? -1 : 0;
    } else if (c == 'q' || c == 'Q') {
        if (c == 'q' && e->modifie) { e->modifie = 0; return ed_echec(e, "texte modifie non ecrit"); }
        return 1;
    } else if (c == 'H') {
        e->aide = !e->aide;
        if (e->aide && e->erreur) puts(e->erreur);
    } else if (c == 'h') { if (e->erreur) puts(e->erreur); }
    else if (c == 'P') e->prompt = !e->prompt;
    else if (!c) {
        x = nb ? b : e->cur + 1;
        if (x < 1 || x > e->n) return ed_echec(e, "adresse incorrecte");
        return ed_montre(e, x, x, 0, 0);
    } else return ed_echec(e, "commande inconnue");
    if (*p == 'p' || *p == 'n' || *p == 'l') return ed_montre(e, e->cur, e->cur, *p == 'n', *p == 'l');
    return 0;
}
static int fait_ed(int ac, char **av)
{
    static struct ed e; int i = 1, echecs = 0;
    e.invite = "*";
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!av[i][1] || !strcmp(av[i], "-s")) e.silence = 1;
        else if (av[i][1] == 'p') { e.invite = valeur(av[i] + 1, &i, ac, av); e.prompt = 1; if (!e.invite) return usage("ed [-s] [-p invite] [fichier]"); }
        else return usage("ed [-s] [-p invite] [fichier]");
    }
    ed_place(&e, 1);
    if (i < ac) {
        strncpy(e.nom, av[i], sizeof e.nom - 1);
        ed_lit(&e, e.nom, 0);
        e.modifie = 0;
    }
    char *t = NULL; size_t cap = 0; int tty = isatty(0);
    for (;;) {
        if (e.prompt) fputs(e.invite, stdout);
        fflush(stdout);
        int fin = !ligne_de(stdin, &t, &cap);
        int r = ed_commande(&e, fin ? "q" : t);
        if (r < 0) {
            puts("?"); if (e.aide) puts(e.erreur);
            echecs = 1;
            if (!tty) { fflush(stdout); return 1; }     /* un script s'arrete a la premiere erreur */
        } else if (r) break;
        else if (fin) break;
    }
    fflush(stdout);
    return tty ? 0 : echecs;
}
