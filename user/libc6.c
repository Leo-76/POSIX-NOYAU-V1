/* Expressions rationnelles : le motif devient un arbre, parcouru avec retour arriere */
#include <libc.h>
#include <regex.h>

enum { N_CAR, N_TOUT, N_ENS, N_DEBUT, N_FIN, N_GROUPE, N_FERME, N_REPETE, N_REF };
struct nd {
    int type, c, groupe, min, max;              /* max < 0 : sans borne */
    unsigned char ens[32];
    struct nd *suiv, *fils, *alt;               /* suite ; contenu d'un groupe ou d'une repetition ; autre branche */
};
struct analyse { const char *p; int ere, icase, erreur, ngroupes; };

static struct nd *nouveau(struct analyse *a, int type)
{
    struct nd *n = calloc(1, sizeof *n);
    if (!n) { a->erreur = REG_ESPACE; return NULL; }
    n->type = type;
    return n;
}
static void met_ens(struct analyse *a, struct nd *n, int c)
{
    n->ens[c >> 3] |= 1 << (c & 7);
    if (a->icase && isalpha(c)) { int d = c ^ 32; n->ens[d >> 3] |= 1 << (d & 7); }
}
static int classe(const char *nom, size_t l, int c)
{
    static const char *const noms[] = { "alpha", "digit", "alnum", "space", "upper", "lower", "punct", "xdigit", "cntrl", "print", "graph", "blank" };
    int i = 0;
    while (i < 12 && !(strlen(noms[i]) == l && !strncmp(noms[i], nom, l))) i++;
    switch (i) {
    case 0: return isalpha(c); case 1: return isdigit(c); case 2: return isalnum(c); case 3: return isspace(c);
    case 4: return isupper(c); case 5: return islower(c); case 6: return ispunct(c); case 7: return isxdigit(c);
    case 8: return iscntrl(c); case 9: return isprint(c); case 10: return isgraph(c); case 11: return c == ' ' || c == '\t';
    }
    return -1;
}
static struct nd *crochets(struct analyse *a)
{
    struct nd *n = nouveau(a, N_ENS);
    if (!n) return NULL;
    int non = *a->p == '^', premier = 1;
    if (non) a->p++;
    while (*a->p && (*a->p != ']' || premier)) {
        premier = 0;
        if (a->p[0] == '[' && a->p[1] == ':') {
            const char *f = strstr(a->p + 2, ":]");
            if (!f || classe(a->p + 2, f - a->p - 2, 'a') < 0) { a->erreur = REG_ECTYPE; return n; }
            for (int c = 1; c < 256; c++) if (classe(a->p + 2, f - a->p - 2, c) > 0) met_ens(a, n, c);
            a->p = f + 2;
            continue;
        }
        int c = (unsigned char)*a->p++;
        if (a->p[0] == '-' && a->p[1] && a->p[1] != ']') {
            int d = (unsigned char)a->p[1]; a->p += 2;
            if (d < c) { a->erreur = REG_ERANGE; return n; }
            for (; c <= d; c++) met_ens(a, n, c);
        } else met_ens(a, n, c);
    }
    if (*a->p != ']') { a->erreur = REG_EBRACK; return n; }
    a->p++;
    if (non) { for (int i = 0; i < 32; i++) n->ens[i] = ~n->ens[i]; n->ens['\n' >> 3] &= ~(1 << ('\n' & 7)); }
    return n;
}
static struct nd *alternative(struct analyse *a, int profondeur);
static int fin_branche(struct analyse *a, int profondeur)
{
    if (!*a->p) return 1;
    if (a->ere) return *a->p == '|' || (*a->p == ')' && profondeur);
    return a->p[0] == '\\' && a->p[1] == ')';
}
static struct nd *atome(struct analyse *a, int profondeur, int debut)
{
    const char *p = a->p;
    int c = (unsigned char)*p;
    if (c == '.') { a->p++; return nouveau(a, N_TOUT); }
    if (c == '[') { a->p++; return crochets(a); }
    if (c == '^' && (a->ere || debut)) { a->p++; return nouveau(a, N_DEBUT); }
    if (c == '$' && (a->ere || !p[1] || (p[1] == '\\' && p[2] == ')'))) { a->p++; return nouveau(a, N_FIN); }
    if (a->ere ? c == '(' : c == '\\' && p[1] == '(') {
        a->p += a->ere ? 1 : 2;
        struct nd *g = nouveau(a, N_GROUPE);
        if (!g) return NULL;
        g->groupe = ++a->ngroupes;
        g->fils = alternative(a, profondeur + 1);
        if (a->ere ? *a->p != ')' : !(a->p[0] == '\\' && a->p[1] == ')')) { a->erreur = REG_EPAREN; return g; }
        a->p += a->ere ? 1 : 2;
        return g;
    }
    if (a->ere && (c == '*' || c == '+' || c == '?' || c == '{')) { a->erreur = REG_BADRPT; return NULL; }
    if (c == '\\') {
        c = (unsigned char)p[1];
        if (!c) { a->erreur = REG_EESCAPE; return NULL; }
        a->p += 2;
        if (!a->ere && c == ')') { a->erreur = REG_EPAREN; return NULL; }
        if (c >= '1' && c <= '9') {
            if (c - '0' > a->ngroupes) a->erreur = REG_ESUBREG;
            struct nd *r = nouveau(a, N_REF);
            if (r) r->groupe = c - '0';
            return r;
        }
        if (c == 'n') c = '\n'; else if (c == 't') c = '\t';
    } else a->p++;
    struct nd *n = nouveau(a, N_CAR);
    if (n) n->c = c;
    return n;
}
static int nombre(struct analyse *a) { if (!isdigit(*a->p)) return -1; int v = 0; while (isdigit(*a->p)) { v = v * 10 + *a->p++ - '0'; if (v > 255) a->erreur = REG_BADBR; } return v; }
static struct nd *branche(struct analyse *a, int profondeur)
{
    struct nd *tete = NULL, **fin = &tete;
    int debut = 1;
    while (!a->erreur && !fin_branche(a, profondeur)) {
        struct nd *n = atome(a, profondeur, debut);
        if (!n) break;
        debut = n->type == N_DEBUT;
        while (!a->erreur && n->type != N_DEBUT) {
            int min, max;
            if (*a->p == '*') a->p++, min = 0, max = -1;
            else if (a->ere && *a->p == '+') a->p++, min = 1, max = -1;
            else if (a->ere && *a->p == '?') a->p++, min = 0, max = 1;
            else if (a->ere ? *a->p == '{' : a->p[0] == '\\' && a->p[1] == '{') {
                a->p += a->ere ? 1 : 2;
                min = max = nombre(a);
                if (min < 0) { a->erreur = REG_BADBR; break; }
                if (*a->p == ',') { a->p++; max = nombre(a); }
                if (!a->ere) { if (*a->p == '\\') a->p++; else a->erreur = REG_EBRACE; }
                if (*a->p != '}') { a->erreur = REG_EBRACE; break; }
                a->p++;
                if (max >= 0 && max < min) { a->erreur = REG_BADBR; break; }
            } else break;
            struct nd *r = nouveau(a, N_REPETE);
            if (!r) return tete;
            r->fils = n; r->min = min; r->max = max; n = r;
        }
        *fin = n; fin = &n->suiv;
    }
    return tete;
}
/* un groupe contient toujours une liste de branches chainees par alt */
static struct nd *alternative(struct analyse *a, int profondeur)
{
    struct nd *tete = NULL, **fin = &tete;
    for (;;) {
        struct nd *b = nouveau(a, N_FERME);             /* porteur d'une branche */
        if (!b) return tete;
        b->fils = branche(a, profondeur);
        *fin = b; fin = &b->alt;
        if (a->erreur || !a->ere || *a->p != '|') return tete;
        a->p++;
    }
}
/* ---------- recherche ---------- */
struct suite { const struct nd *n; const struct suite *apres; int ferme, repete, fait; const char *depart; };
struct etat { const char *debut; int drapeaux, eflags, pas; regmatch_t g[10]; };
static const char *essaie(struct etat *e, const struct nd *n, const char *s, const struct suite *k);
static const char *continue_(struct etat *e, const char *s, const struct suite *k);
/* une repetition : encore un tour (gourmand), sinon la suite */
static const char *repete(struct etat *e, const struct nd *r, int fait, const char *s, const struct suite *k)
{
    if (++e->pas > 2000000) return NULL;
    if (r->max < 0 || fait < r->max) {
        struct suite k2 = { r, k, 0, 1, fait + 1, s };
        const char *f = essaie(e, r->fils, s, &k2);
        if (f) return f;
    }
    return fait >= r->min ? continue_(e, s, k) : NULL;
}
static const char *continue_(struct etat *e, const char *s, const struct suite *k)
{
    if (!k) return s;
    if (k->ferme) {                             /* fin d'un groupe */
        int g = k->n->groupe; regmatch_t avant = e->g[g < 10 ? g : 0];
        if (g < 10) e->g[g] = (regmatch_t){ k->depart - e->debut, s - e->debut };
        const char *f = essaie(e, k->n->suiv, s, k->apres);
        if (!f && g < 10) e->g[g] = avant;
        return f;
    }
    if (k->repete) {
        if (s == k->depart && k->fait > k->n->min) return NULL;       /* tour vide */
        const struct nd *r = k->n;
        const char *f = NULL;
        if (r->max < 0 || k->fait < r->max) { struct suite k2 = { r, k->apres, 0, 1, k->fait + 1, s }; f = s == k->depart ? NULL : essaie(e, r->fils, s, &k2); }
        return f ? f : k->fait >= r->min ? essaie(e, r->suiv, s, k->apres) : repete(e, r, k->fait, s, k->apres);
    }
    return essaie(e, k->n, s, k->apres);
}
/* essaie de reconnaitre la suite de noeuds n puis k a partir de s ; rend la fin ou NULL */
static const char *essaie(struct etat *e, const struct nd *n, const char *s, const struct suite *k)
{
    for (;; n = n->suiv) {
        if (!n) return continue_(e, s, k);
        int c = (unsigned char)*s;
        switch (n->type) {
        case N_CAR: if (!c || (e->drapeaux & REG_ICASE ? tolower(c) != tolower(n->c) : c != n->c)) return NULL; s++; break;
        case N_TOUT: if (!c || (c == '\n' && (e->drapeaux & REG_NEWLINE))) return NULL; s++; break;
        case N_ENS: if (!c || !(n->ens[c >> 3] & (1 << (c & 7)))) return NULL; s++; break;
        case N_DEBUT: if (!((s == e->debut && !(e->eflags & REG_NOTBOL)) || ((e->drapeaux & REG_NEWLINE) && s > e->debut && s[-1] == '\n'))) return NULL; break;
        case N_FIN: if (!((!c && !(e->eflags & REG_NOTEOL)) || ((e->drapeaux & REG_NEWLINE) && c == '\n'))) return NULL; break;
        case N_REF: {
            regmatch_t m = e->g[n->groupe];
            if (m.rm_so < 0 || strncmp(e->debut + m.rm_so, s, m.rm_eo - m.rm_so)) return NULL;
            s += m.rm_eo - m.rm_so;
            break;
        }
        case N_GROUPE: {
            struct suite ferme = { n, k, 1, 0, 0, s };
            for (const struct nd *b = n->fils; b; b = b->alt) {
                const char *f = essaie(e, b->fils, s, &ferme);
                if (f) return f;
            }
            return NULL;
        }
        case N_REPETE: {
            /* cas courant : repetition d'un seul caractere, sans recursion par tour */
            int t = n->fils->type;
            if (t == N_CAR || t == N_TOUT || t == N_ENS) {
                struct nd un = *n->fils; un.suiv = NULL;
                long nb = 0;
                while ((n->max < 0 || nb < n->max) && essaie(e, &un, s + nb, NULL)) nb++;
                for (; nb >= n->min; nb--) { const char *f = essaie(e, n->suiv, s + nb, k); if (f) return f; }
                return NULL;
            }
            return repete(e, n, 0, s, k);
        }
        default: return NULL;
        }
    }
}
static void libere(struct nd *n)
{
    while (n) { struct nd *s = n->suiv; libere(n->fils); libere(n->alt); free(n); n = s; }
}
int regcomp(regex_t *r, const char *motif, int drapeaux)
{
    struct analyse a = { motif, !!(drapeaux & REG_EXTENDED), !!(drapeaux & REG_ICASE), 0, 0 };
    struct nd *racine = nouveau(&a, N_GROUPE);
    if (!racine) return REG_ESPACE;
    racine->fils = alternative(&a, 0);
    if (!a.erreur && *a.p) a.erreur = REG_EPAREN;
    if (a.erreur) { libere(racine); return a.erreur; }
    r->__noeuds = racine; r->__drapeaux = drapeaux; r->re_nsub = a.ngroupes;
    return 0;
}
int regexec(const regex_t *r, const char *s, size_t n, regmatch_t *m, int eflags)
{
    struct etat e = { s, r->__drapeaux, eflags, 0 };
    for (const char *p = s;; p++) {
        for (int i = 0; i < 10; i++) e.g[i] = (regmatch_t){ -1, -1 };
        const char *f = essaie(&e, r->__noeuds, p, NULL);
        if (f) {
            if (!(r->__drapeaux & REG_NOSUB)) for (size_t i = 0; i < n; i++) m[i] = i == 0 ? (regmatch_t){ p - s, f - s } : i < 10 ? e.g[i] : (regmatch_t){ -1, -1 };
            return 0;
        }
        if (!*p) return REG_NOMATCH;
    }
}
void regfree(regex_t *r) { libere(r->__noeuds); r->__noeuds = NULL; }
size_t regerror(int e, const regex_t *r, char *d, size_t n)
{
    static const char *const m[] = { "ok", "aucune correspondance", "motif incorrect", "element de classement inconnu", "classe inconnue",
        "echappement final", "reference incorrecte", "crochet non ferme", "parenthese non fermee", "accolade non fermee", "bornes incorrectes",
        "intervalle incorrect", "plus de memoire", "repetition sans objet" };
    const char *s = e >= 0 && e < 14 ? m[e] : "erreur";
    if (n) snprintf(d, n, "%s", s);
    return strlen(s) + 1;
}
