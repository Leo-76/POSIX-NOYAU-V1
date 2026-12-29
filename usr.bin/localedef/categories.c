/* les six categories */
#include "localedef.h"

static const char *blancs(const char *p) { while (*p == ' ' || *p == '\t') p++; return p; }
static int fin_de(const char *l, const char *cat)
{
    if (strncmp(l, "END", 3) || (l[3] != ' ' && l[3] != '\t')) return 0;
    const char *p = blancs(l + 3);
    return !strncmp(p, cat, strlen(cat));
}
/* ---------- LC_CTYPE ---------- */
static const char *const classes[] = { "upper", "lower", "alpha", "digit", "space", "cntrl", "punct", "graph", "print", "xdigit", "blank", "alnum" };
#define NCLASSES 12
static void classe_intervalle(unsigned bit, long a, long b, int pas)
{
    if (b - a > MAXCAR) fatal("%s", "intervalle trop grand");
    for (long c = a; c <= b; c += pas) caractere(c)->classes |= bit;
}
static void liste_classe(const char *p, unsigned bit)
{
    long dernier = -1; int points = 0, pas = 1;
    while (*(p = blancs(p))) {
        if (*p == ';') { p++; continue; }
        if (!strncmp(p, "..", 2)) {
            points = 1; pas = 1;
            while (*p == '.') p++;
            if (*p == '(') { pas = atoi(p + 1); p = strchr(p, ')'); if (!p || pas < 1) fatal("%s", "intervalle incorrect"); p++; if (!strncmp(p, "..", 2)) p += 2; }
            continue;
        }
        long c; const char *s = element(p, &c);
        if (!s) {                               /* element inconnu : on le saute */
            avertit("caractere inconnu : %s", p);
            p += strcspn(p, ";");
            continue;
        }
        p = s;
        if (points) { if (dernier < 0 || c < dernier) fatal("%s", "intervalle incorrect"); classe_intervalle(bit, dernier, c, pas); points = 0; }
        else caractere(c)->classes |= bit;
        dernier = c;
    }
}
static void liste_paires(const char *p, int vers_majuscule)
{
    while (*(p = blancs(p))) {
        if (*p == ';') { p++; continue; }
        long a, b;
        if (*p != '(' || !(p = element(blancs(p + 1), &a)) || *(p = blancs(p)) != ',' || !(p = element(blancs(p + 1), &b)) || *(p = blancs(p)) != ')')
            fatal("%s", "paire (de,vers) attendue");
        p++;
        if (vers_majuscule) caractere(a)->majuscule = b; else caractere(a)->minuscule = b;
    }
}
/* classes impliquees et valeurs par defaut */
static void termine_ctype(unsigned vues, int tolower_dit)
{
    if (!(vues & LOC_UPPER)) classe_intervalle(LOC_UPPER, 'A', 'Z', 1);
    if (!(vues & LOC_LOWER)) classe_intervalle(LOC_LOWER, 'a', 'z', 1);
    classe_intervalle(LOC_DIGIT, '0', '9', 1);
    for (const char *p = "\t\n\v\f\r "; *p; p++) caractere(*p)->classes |= LOC_SPACE;
    if (!(vues & LOC_CNTRL)) { classe_intervalle(LOC_CNTRL, 0, 31, 1); caractere(127)->classes |= LOC_CNTRL; }
    if (!(vues & LOC_PUNCT))
        for (int c = 33; c < 127; c++) if (!((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z'))) caractere(c)->classes |= LOC_PUNCT;
    classe_intervalle(LOC_XDIGIT, '0', '9', 1);
    if (!(vues & LOC_XDIGIT)) { classe_intervalle(LOC_XDIGIT, 'A', 'F', 1); classe_intervalle(LOC_XDIGIT, 'a', 'f', 1); }
    caractere('\t')->classes |= LOC_BLANK; caractere(' ')->classes |= LOC_BLANK;
    caractere(' ')->classes |= LOC_PRINT;
    for (unsigned i = 0; i < ncars; i++) {
        struct loc_car *c = &cars[i];
        if (c->classes & (LOC_UPPER | LOC_LOWER)) c->classes |= LOC_ALPHA;
        if (c->classes & (LOC_ALPHA | LOC_DIGIT)) c->classes |= LOC_ALNUM;
        if (c->classes & (LOC_ALPHA | LOC_DIGIT | LOC_PUNCT | LOC_XDIGIT)) c->classes |= LOC_GRAPH;
        if (c->classes & LOC_GRAPH) c->classes |= LOC_PRINT;
        if (c->classes & LOC_CNTRL && c->classes & (LOC_GRAPH | LOC_PRINT)) avertit("%s", "un caractere de controle est aussi imprimable");
    }
    for (int c = 'a'; c <= 'z'; c++) if (!caractere(c)->majuscule) caractere(c)->majuscule = c - 32;
    if (!tolower_dit) {                         /* par defaut : l'inverse de toupper */
        for (unsigned i = 0; i < ncars; i++) if (cars[i].majuscule) {
            unsigned de = cars[i].code, vers = cars[i].majuscule;
            caractere(vers)->minuscule = de;
        }
    }
    for (int c = 'A'; c <= 'Z'; c++) if (!caractere(c)->minuscule) caractere(c)->minuscule = c + 32;
}
static void cat_ctype(void)
{
    char *l; unsigned vues = 0; int lower = 0;
    while ((l = ligne_source()) && !fin_de(l, "LC_CTYPE")) {
        size_t n = strcspn(l, " \t");
        const char *reste = blancs(l + n);
        l[n] = 0;
        int k = 0;
        while (k < NCLASSES && strcmp(l, classes[k])) k++;
        if (k < NCLASSES) { vues |= 1u << k; liste_classe(reste, 1u << k); }
        else if (!strcmp(l, "toupper")) liste_paires(reste, 1);
        else if (!strcmp(l, "tolower")) lower = 1, liste_paires(reste, 0);
        else if (!strcmp(l, "copy")) avertit("%s", "copy n'est admis que pour \"POSIX\" dans LC_CTYPE");
        else avertit("mot-cle non pris en charge : %s", l);
    }
    if (!l) fatal("%s", "END LC_CTYPE absent");
    termine_ctype(vues, lower);
}
/* ---------- LC_COLLATE ---------- */
struct entree { long code; char nom[32]; char poids[LOC_NIVEAUX][32]; unsigned rang; };
static struct entree ordre[MAXCAR];
static int nordre;
static char declares[256][32];
static int ndeclares;
static void jeton(const char **p, char *d, size_t cap)
{
    const char *s = blancs(*p); size_t n = 0;
    if (*s == '<') { while (*s && n < cap - 1) { d[n++] = *s; if (*s++ == '>') break; } }
    else if (!strncmp(s, "IGNORE", 6)) { n = 6; memcpy(d, s, 6); s += 6; }
    else if (*s == '"') { d[0] = '"'; n = 1; for (s++; *s && *s != '"'; s++) {} if (*s) s++; }
    else while (*s && *s != ';' && *s != ' ' && *s != '\t' && n < cap - 1) { if (*s == echappement && s[1]) d[n++] = *s++; d[n++] = *s++; }
    d[n] = 0;
    *p = s;
}
static int declare(const char *nom) { for (int i = 0; i < ndeclares; i++) if (!strcmp(declares[i], nom)) return 1; return 0; }
/* le rang d'un symbole de poids dans l'ordre */
static unsigned rang_de(const char *nom)
{
    for (int i = 0; i < nordre; i++) if (!strcmp(ordre[i].nom, nom)) return ordre[i].rang;
    long c;
    const char *s = element(nom, &c);
    if (s && !*s) for (int i = 0; i < nordre; i++) if (ordre[i].code == c) return ordre[i].rang;
    avertit("poids inconnu : %s", nom);
    return 0;
}
static void cat_collate(void)
{
    char *l; int dans = 0, trois_points = 0; long precedent = -1;
    nordre = 0; niveaux = 1;
    unsigned rang = 1;
    while ((l = ligne_source()) && !fin_de(l, "LC_COLLATE")) {
        const char *p = l; char mot[32];
        if (!strncmp(l, "order_start", 11)) {
            dans = 1;
            niveaux = 1;
            for (p = l + 11; *p; p++) if (*p == ';') niveaux++;
            if (niveaux > LOC_NIVEAUX) { avertit("%s", "trois niveaux au plus"); niveaux = LOC_NIVEAUX; }
            if (strstr(l, "backward") || strstr(l, "position")) avertit("%s", "backward et position ne sont pas pris en charge");
            continue;
        }
        if (!strncmp(l, "order_end", 9)) { dans = 0; continue; }
        if (!strncmp(l, "collating-symbol", 16)) { p = l + 16; jeton(&p, mot, sizeof mot); if (ndeclares < 256) strcpy(declares[ndeclares++], mot); continue; }
        if (!strncmp(l, "collating-element", 17)) { avertit("%s", "collating-element n'est pas pris en charge"); continue; }
        if (!strncmp(l, "copy", 4)) { avertit("%s", "copy n'est admis que pour \"POSIX\" dans LC_COLLATE"); continue; }
        if (!dans) fatal("ligne hors de order_start : %s", l);
        jeton(&p, mot, sizeof mot);
        if (!strcmp(mot, "...")) { trois_points = 1; continue; }
        struct entree *e = &ordre[nordre];
        if (nordre == MAXCAR) fatal("%s", "ordre trop long");
        memset(e, 0, sizeof *e);
        strcpy(e->nom, mot);
        if (!strcmp(mot, "UNDEFINED")) e->code = -2;
        else if (declare(mot)) e->code = -1;
        else {
            const char *s = element(mot, &e->code);
            if (!s || *s) { avertit("element inconnu : %s", mot); continue; }
        }
        for (unsigned k = 0; k < niveaux && *(p = blancs(p)); k++) {
            jeton(&p, e->poids[k], sizeof e->poids[k]);
            p = blancs(p);
            if (*p == ';') p++;
        }
        if (trois_points) {                     /* "..." : les codes entre le precedent et celui-ci */
            if (precedent < 0 || e->code <= precedent) fatal("%s", "\"...\" mal place");
            struct entree garde = *e;
            for (long c = precedent + 1; c < garde.code && nordre < MAXCAR - 1; c++) {
                ordre[nordre].code = c; ordre[nordre].nom[0] = 0; memset(ordre[nordre].poids, 0, sizeof ordre[0].poids);
                ordre[nordre++].rang = rang++;
            }
            ordre[nordre] = garde; e = &ordre[nordre];
            trois_points = 0;
        }
        e->rang = rang++;
        if (e->code == -2) rang += 0x110000;    /* les caracteres non cites se rangent a partir d'ici */
        precedent = e->code;
        nordre++;
    }
    if (!l) fatal("%s", "END LC_COLLATE absent");
    indefini = rang;
    for (int i = 0; i < nordre; i++) if (ordre[i].code == -2) indefini = ordre[i].rang;
    for (int i = 0; i < nordre; i++) {
        if (ordre[i].code < 0) continue;
        unsigned poids[LOC_NIVEAUX] = { 0 };
        for (unsigned k = 0; k < niveaux; k++) {
            const char *m = ordre[i].poids[k];
            if (!strcmp(m, "IGNORE")) poids[k] = 0;
            else if (*m == '"') { avertit("%s", "les poids multiples entre guillemets ne sont pas pris en charge"); poids[k] = ordre[i].rang; }
            else poids[k] = !*m || !strcmp(m, "...") ? ordre[i].rang : rang_de(m);
        }
        memcpy(caractere(ordre[i].code)->poids, poids, sizeof poids);
    }
}
/* ---------- categories a mots-cles ---------- */
/* ajoute un caractere a la valeur, code selon le jeu */
static void met_code(char *d, size_t cap, size_t *n, long c)
{
    if (!utf8 || c < 0x80) { if (*n < cap - 1) d[(*n)++] = c; return; }
    int k = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    if (*n + k >= cap) return;
    for (int i = k - 1; i > 0; i--, c >>= 6) d[*n + i] = 0x80 | (c & 63);
    d[*n] = (0xf00 >> k) | c;
    *n += k;
}
/* une chaine entre guillemets ; rend la suite, NULL si mal formee */
static const char *chaine(const char *p, char *d, size_t cap, size_t *n)
{
    if (*p != '"') return NULL;
    for (p++; *p && *p != '"';) {
        long c; const char *s = element(p, &c);
        if (!s) return NULL;
        p = s;
        met_code(d, cap, n, c);
    }
    return *p == '"' ? p + 1 : NULL;
}
struct mot { const char *cat, *nom; char genre; int nombre; };   /* genre : s chaine(s), n nombre, g groupement */
static const struct mot mots[] = {
    { "LC_NUMERIC", "decimal_point", 's', 1 }, { "LC_NUMERIC", "thousands_sep", 's', 1 }, { "LC_NUMERIC", "grouping", 'g', 0 },
    { "LC_MONETARY", "int_curr_symbol", 's', 1 }, { "LC_MONETARY", "currency_symbol", 's', 1 }, { "LC_MONETARY", "mon_decimal_point", 's', 1 },
    { "LC_MONETARY", "mon_thousands_sep", 's', 1 }, { "LC_MONETARY", "mon_grouping", 'g', 0 }, { "LC_MONETARY", "positive_sign", 's', 1 },
    { "LC_MONETARY", "negative_sign", 's', 1 }, { "LC_MONETARY", "int_frac_digits", 'n', 0 }, { "LC_MONETARY", "frac_digits", 'n', 0 },
    { "LC_MONETARY", "p_cs_precedes", 'n', 0 }, { "LC_MONETARY", "p_sep_by_space", 'n', 0 }, { "LC_MONETARY", "n_cs_precedes", 'n', 0 },
    { "LC_MONETARY", "n_sep_by_space", 'n', 0 }, { "LC_MONETARY", "p_sign_posn", 'n', 0 }, { "LC_MONETARY", "n_sign_posn", 'n', 0 },
    { "LC_MONETARY", "int_p_cs_precedes", 'n', 0 }, { "LC_MONETARY", "int_p_sep_by_space", 'n', 0 }, { "LC_MONETARY", "int_n_cs_precedes", 'n', 0 },
    { "LC_MONETARY", "int_n_sep_by_space", 'n', 0 }, { "LC_MONETARY", "int_p_sign_posn", 'n', 0 }, { "LC_MONETARY", "int_n_sign_posn", 'n', 0 },
    { "LC_TIME", "abday", 's', 7 }, { "LC_TIME", "day", 's', 7 }, { "LC_TIME", "abmon", 's', 12 }, { "LC_TIME", "mon", 's', 12 },
    { "LC_TIME", "d_t_fmt", 's', 1 }, { "LC_TIME", "d_fmt", 's', 1 }, { "LC_TIME", "t_fmt", 's', 1 }, { "LC_TIME", "am_pm", 's', 2 },
    { "LC_TIME", "t_fmt_ampm", 's', 1 }, { "LC_MESSAGES", "yesexpr", 's', 1 }, { "LC_MESSAGES", "noexpr", 's', 1 },
    { "LC_MESSAGES", "yesstr", 's', 1 }, { "LC_MESSAGES", "nostr", 's', 1 } };
static void cat_mots(const char *cat)
{
    char *l;
    while ((l = ligne_source()) && !fin_de(l, cat)) {
        size_t n = strcspn(l, " \t");
        const char *p = blancs(l + n);
        l[n] = 0;
        if (!strcmp(l, "copy")) { avertit("%s", "copy n'est admis que pour \"POSIX\""); continue; }
        size_t k = 0;
        while (k < sizeof mots / sizeof *mots && (strcmp(mots[k].cat, cat) || strcmp(mots[k].nom, l))) k++;
        if (k == sizeof mots / sizeof *mots) { avertit("mot-cle non pris en charge : %s", l); continue; }
        static char v[2048]; size_t nv = 0; int nb = 0;
        if (mots[k].genre == 's') {
            for (;;) {
                p = chaine(p, v, sizeof v, &nv);
                if (!p) fatal("chaine incorrecte pour %s", l);
                nb++;
                p = blancs(p);
                if (*p != ';') break;
                p = blancs(p + 1);
                if (nv < sizeof v - 1) v[nv++] = LOC_SEP;
            }
            if (nb != mots[k].nombre) fatal("%s : nombre d'elements incorrect", l);
        } else {
            for (;;) {
                char *f; long x = strtol(p, &f, 10);
                if (f == p || x < -1 || x > 100) fatal("nombre incorrect pour %s", l);
                if (mots[k].genre == 'n') { nv = snprintf(v, sizeof v, "%ld", x); p = blancs(f); break; }
                if (x && nv < sizeof v - 1) v[nv++] = x < 0 ? 127 : x;
                p = blancs(f);
                if (*p != ';') break;
                p = blancs(p + 1);
            }
        }
        if (*p) fatal("texte en trop apres %s", l);
        v[nv] = 0;
        mot_ajoute(l, v);
    }
    if (!l) fatal("fin de %s absente", cat);
}
void categorie_posix(const char *nom)
{
    if (!strcmp(nom, "LC_CTYPE")) termine_ctype(0, 0);
}
void categorie(const char *nom)
{
    /* copy "POSIX" : la categorie reste celle de la locale integree */
    char *l = ligne_source();
    if (!l) fatal("fin de %s absente", nom);
    if (!strncmp(l, "copy", 4) && (strstr(l, "\"POSIX\"") || strstr(l, "\"C\""))) {
        if (!(l = ligne_source()) || !fin_de(l, nom)) fatal("END %s attendu", nom);
        categorie_posix(nom);
        return;
    }
    /* la premiere ligne est deja lue : la traiter avec les autres */
    ligne_rend(l);
    if (!strcmp(nom, "LC_CTYPE")) cat_ctype();
    else if (!strcmp(nom, "LC_COLLATE")) cat_collate();
    else cat_mots(nom);
}
