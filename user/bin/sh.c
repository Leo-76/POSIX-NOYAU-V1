/* Shell dans l'esprit du "Shell Command Language" POSIX : listes, tubes, redirections et documents
   en ligne, if / while / until / for / case, groupes, sous-shells, fonctions, $(...), $((...)),
   ${v:-m}, jokers, controle des travaux, edition de ligne avec historique et completion. */
#include <libc.h>
#define NJ 16
#define NH 100

static void *alloue(size_t n) { void *p = calloc(1, n ? n : 1); if (!p) { dprintf(2, "sh: plus de memoire\n"); exit(2); } return p; }
static char *copie(const char *s, size_t n) { char *d = alloue(n + 1); memcpy(d, s, n); return d; }

/* ---------- tampons ---------- */
struct tampon { char *s; size_t n, cap; };
static void ajoute(struct tampon *t, char c)
{
    if (t->n + 2 > t->cap) { t->cap = t->cap * 2 + 32; t->s = realloc(t->s, t->cap); if (!t->s) exit(2); }
    t->s[t->n++] = c; t->s[t->n] = 0;
}
/* meme vide, le tampon est alloue : t->s est toujours une chaine */
static void ajoute_s(struct tampon *t, const char *s) { if (!t->s) { ajoute(t, 0); t->n--; } while (*s) ajoute(t, *s++); }
struct liste { char **v; int n, cap; };
static void pousse(struct liste *l, char *s)
{
    if (l->n + 2 > l->cap) { l->cap = l->cap * 2 + 8; l->v = realloc(l->v, l->cap * sizeof *l->v); if (!l->v) exit(2); }
    l->v[l->n++] = s; l->v[l->n] = 0;
}

/* ---------- etat du shell ---------- */
static struct var { char *nom, *val; int exportee, lecture_seule; struct var *suiv; } *vars;
static struct fonction { char *nom; struct noeud *corps; struct fonction *suiv; } *fonctions;
static struct job { pid_t pgid, dernier; int vivants, arrete, statut; char cmd[64]; } jobs[NJ];
static int statut, interactif, sous_shell, opt_e, opt_x, opt_u, opt_f, opt_C, opt_a, opt_n;
static struct alias { char *nom, *val; struct alias *suiv; } *aliases;
static struct alias *cherche_alias(const char *n) { for (struct alias *a = aliases; a; a = a->suiv) if (!strcmp(a->nom, n)) return a; return NULL; }
static int nsubst;
static int casse, continue_, retour, dans_boucle, dans_fonction;
static char **params; static int nparams; static const char *nom0 = "sh";
static pid_t shell_pgid, shell_pid, dernier_fond;
static char *pieges[NSIG]; static volatile int recu[NSIG];

static struct var *cherche_var(const char *n) { for (struct var *v = vars; v; v = v->suiv) if (!strcmp(v->nom, n)) return v; return NULL; }
static const char *lit_var(const char *n) { struct var *v = cherche_var(n); return v ? v->val : NULL; }
static int pose_var(const char *n, const char *val, int exporte)
{
    struct var *v = cherche_var(n);
    if (!v) { v = alloue(sizeof *v); v->nom = copie(n, strlen(n)); v->suiv = vars; vars = v; }
    if (v->lecture_seule) { dprintf(2, "sh: %s : lecture seule\n", n); return 1; }
    if (val) { char *c = copie(val, strlen(val)); free(v->val); v->val = c; }
    if (exporte || (opt_a && val)) v->exportee = 1;
    if (v->exportee && v->val) setenv(n, v->val, 1);
    return 0;
}
static void retire_var(const char *n)
{
    for (struct var **p = &vars; *p; p = &(*p)->suiv) if (!strcmp((*p)->nom, n)) {
        if ((*p)->lecture_seule) return;
        struct var *v = *p; *p = v->suiv; unsetenv(n); free(v->nom); free(v->val); free(v); return;
    }
}
static struct fonction *cherche_fonction(const char *n) { for (struct fonction *f = fonctions; f; f = f->suiv) if (!strcmp(f->nom, n)) return f; return NULL; }

/* ---------- analyse ---------- */
enum { N_CMD, N_TUBE, N_NON, N_ET, N_OU, N_SUITE, N_FOND, N_SOUS, N_GROUPE, N_SI, N_TANT, N_JUSQUA, N_POUR, N_CAS, N_FONCTION };
enum { R_LIRE, R_ECRIRE, R_AJOUTER, R_FORCE, R_LIRE_ECRIRE, R_DUP_ENTREE, R_DUP_SORTIE, R_DOC };
struct redir { int type, fd, cite; char *mot; struct redir *suiv; };
struct cas { struct liste motifs; struct noeud *corps; struct cas *suiv; };
struct noeud { int type; struct noeud *a, *b, *c; struct liste mots; struct redir *redirs; char *nom; struct cas *cas; int sans_in; };

enum { T_FIN, T_MOT, T_NL, T_PV, T_DPV, T_ET, T_ETET, T_TUBE, T_OUOU, T_PO, T_PF, T_REDIR };
struct entree {
    int fd; const char *texte;      /* fd >= 0 : lu au fur et a mesure */
    struct tampon l; size_t pos; int fini, premiere;
    int jeton, redir, redir_fd; char *mot; int avance, erreur;
    struct redir *docs[16]; int ndocs, sans_tab[16];
    struct { const char *nom; size_t fin; } actifs[16]; int nactifs;   /* alias en cours de developpement */
};
static int lit_ligne(struct entree *e, int suite);

static int car(struct entree *e)
{
    while (e->pos >= e->l.n) {
        if (e->fini || !lit_ligne(e, !e->premiere)) { e->fini = 1; return 0; }
        e->premiere = 0;
    }
    return e->l.s[e->pos];
}
static int suivant(struct entree *e) { int c = car(e); if (c) e->pos++; return c; }

static void erreur(struct entree *e, const char *m) { if (!e->erreur) dprintf(2, "sh: erreur de syntaxe : %s\n", m); e->erreur = 1; }
static void copie_quote(struct entree *e, struct tampon *t, char q);
/* dans $( ), la ")" d'un motif de case ne ferme rien : on suit les mots case et esac */
struct mots_case { char m[8]; int n, prof; };
static void suit_case(struct mots_case *k, int c)
{
    if (isalnum(c) || c == '_') { if (k->n < 7) k->m[k->n] = c; k->n++; return; }
    if (k->n == 4 && !memcmp(k->m, "case", 4)) k->prof++;
    else if (k->n == 4 && !memcmp(k->m, "esac", 4) && k->prof) k->prof--;
    k->n = 0;
}
/* apres un $ ou un ` : copie la construction entiere dans le mot */
static void copie_dollar(struct entree *e, struct tampon *t)
{
    int c = car(e);
    if (c != '(' && c != '{') return;
    char ouvre = c, ferme = c == '(' ? ')' : '}';
    ajoute(t, suivant(e));
    struct mots_case k = { { 0 }, 0, 0 };
    for (int prof = 1; prof;) {
        c = suivant(e);
        if (!c) { erreur(e, "parenthese ou accolade non fermee"); return; }
        ajoute(t, c);
        if (c == '\\') { if ((c = suivant(e))) ajoute(t, c); }
        else if (c == '\'' || c == '"' || c == '`') copie_quote(e, t, c);
        else if (c == ouvre) prof++;
        else if (c == ferme && !(ouvre == '(' && prof == 1 && (suit_case(&k, c), k.prof))) prof--;
        if (c != ferme) suit_case(&k, c);
    }
}
static void copie_quote(struct entree *e, struct tampon *t, char q)
{
    for (;;) {
        int c = suivant(e);
        if (!c) { erreur(e, "guillemet non ferme"); return; }
        ajoute(t, c);
        if (c == q) return;
        if (q != '\'' && c == '\\') { if ((c = suivant(e))) ajoute(t, c); }
        else if (q == '"' && c == '$') copie_dollar(e, t);
        else if (q == '"' && c == '`') copie_quote(e, t, '`');
    }
}
static void lit_documents(struct entree *e)
{
    for (int i = 0; i < e->ndocs; i++) {
        struct redir *r = e->docs[i];
        struct tampon corps = { 0 }, l = { 0 };
        ajoute_s(&corps, "");
        for (;;) {
            int c = suivant(e);
            if (!c && !l.n) break;
            if (c && c != '\n') { ajoute(&l, c); continue; }
            const char *s = l.s ? l.s : "";
            if (e->sans_tab[i]) while (*s == '\t') s++;
            if (!strcmp(s, r->mot)) break;
            ajoute_s(&corps, s); ajoute(&corps, '\n');
            l.n = 0; if (l.s) l.s[0] = 0;
            if (!c) break;
        }
        free(l.s); free(r->mot); r->mot = corps.s;
    }
    e->ndocs = 0;
}
static int lit_jeton(struct entree *e)
{
    int c;
    e->redir_fd = -1;
    for (;;) {
        c = car(e);
        if (c == ' ' || c == '\t') { e->pos++; continue; }
        if (c == '\\' && e->pos + 1 < e->l.n && e->l.s[e->pos + 1] == '\n') { e->pos += 2; continue; }
        if (c == '#') { while ((c = car(e)) && c != '\n') e->pos++; continue; }
        break;
    }
    if (!c) return T_FIN;
    if (strchr(";&|()<>\n", c)) {
        e->pos++;
        int d = c == '\n' ? 0 : car(e);
#define PRENDS(x, t) if (d == (x)) { e->pos++; return (t); }
        switch (c) {
        case '\n': lit_documents(e); return T_NL;
        case ';': PRENDS(';', T_DPV); return T_PV;
        case '&': PRENDS('&', T_ETET); return T_ET;
        case '|': PRENDS('|', T_OUOU); return T_TUBE;
        case '(': return T_PO;
        case ')': return T_PF;
        case '<':
            e->redir = d == '<' ? R_DOC : d == '&' ? R_DUP_ENTREE : d == '>' ? R_LIRE_ECRIRE : R_LIRE;
            if (d == '<' || d == '&' || d == '>') e->pos++;
            return T_REDIR;
        default:
            e->redir = d == '>' ? R_AJOUTER : d == '&' ? R_DUP_SORTIE : d == '|' ? R_FORCE : R_ECRIRE;
            if (d == '>' || d == '&' || d == '|') e->pos++;
            return T_REDIR;
        }
    }
    struct tampon t = { 0 };
    ajoute_s(&t, "");
    while ((c = car(e)) && !strchr(" \t\n;&|()<>", c)) {
        e->pos++;
        if (c == '\\') {
            int d = suivant(e);
            if (d == '\n') continue;
            ajoute(&t, c); if (d) ajoute(&t, d);
            continue;
        }
        ajoute(&t, c);
        if (c == '\'' || c == '"' || c == '`') copie_quote(e, &t, c);
        else if (c == '$') copie_dollar(e, &t);
    }
    /* 2> : un nombre colle a une redirection designe le descripteur */
    if ((c == '<' || c == '>') && t.n == 1 && isdigit(t.s[0])) {
        int n = t.s[0] - '0';
        free(t.s);
        int j = lit_jeton(e);
        e->redir_fd = n;
        return j;
    }
    e->mot = t.s;
    return T_MOT;
}
static int voir(struct entree *e) { if (!e->avance) { e->jeton = lit_jeton(e); e->avance = 1; } return e->jeton; }
static void prend(struct entree *e) { voir(e); e->avance = 0; }
static int est(struct entree *e, const char *m) { return voir(e) == T_MOT && !strcmp(e->mot, m); }
static void sauts(struct entree *e) { while (voir(e) == T_NL) prend(e); }
static void attend(struct entree *e, const char *m)
{
    if (est(e, m)) prend(e);
    else { char t[64]; snprintf(t, sizeof t, "\"%s\" attendu", m); erreur(e, t); }
}
static struct noeud *noeud(int type, struct noeud *a, struct noeud *b) { struct noeud *n = alloue(sizeof *n); n->type = type; n->a = a; n->b = b; return n; }

static struct noeud *liste_cmd(struct entree *e);
static struct noeud *commande(struct entree *e);

static int redirection(struct entree *e, struct noeud *n)
{
    if (voir(e) != T_REDIR) return 0;
    struct redir *r = alloue(sizeof *r), **p = &n->redirs;
    r->type = e->redir;
    r->fd = e->redir_fd >= 0 ? e->redir_fd : r->type == R_LIRE || r->type == R_DOC || r->type == R_DUP_ENTREE || r->type == R_LIRE_ECRIRE ? 0 : 1;
    prend(e);
    int sans_tab = r->type == R_DOC && car(e) == '-';
    if (sans_tab) e->pos++;
    if (voir(e) != T_MOT) { erreur(e, "redirection sans fichier"); return 0; }
    r->mot = e->mot; prend(e);
    if (r->type == R_DOC) {
        char *d = r->mot, *s = r->mot;
        for (; *s; s++) if (*s == '\'' || *s == '"' || *s == '\\') r->cite = 1; else *d++ = *s;
        *d = 0;
        if (e->ndocs < 16) { e->sans_tab[e->ndocs] = sans_tab; e->docs[e->ndocs++] = r; }
    }
    while (*p) p = &(*p)->suiv;
    *p = r;
    return 1;
}
static struct noeud *si(struct entree *e)
{
    struct noeud *n = noeud(N_SI, liste_cmd(e), NULL);
    attend(e, "then");
    n->b = liste_cmd(e);
    if (est(e, "elif")) { prend(e); n->c = si(e); return n; }
    if (est(e, "else")) { prend(e); n->c = liste_cmd(e); }
    attend(e, "fi");
    return n;
}
static struct noeud *composee(struct entree *e)
{
    struct noeud *n;
    if (voir(e) == T_PO) {
        prend(e); n = noeud(N_SOUS, liste_cmd(e), NULL);
        if (voir(e) != T_PF) erreur(e, "\")\" attendu"); else prend(e);
        return n;
    }
    if (est(e, "{")) { prend(e); n = noeud(N_GROUPE, liste_cmd(e), NULL); attend(e, "}"); return n; }
    if (est(e, "if")) { prend(e); return si(e); }
    if (est(e, "while") || est(e, "until")) {
        n = noeud(e->mot[0] == 'w' ? N_TANT : N_JUSQUA, NULL, NULL); prend(e);
        n->a = liste_cmd(e); attend(e, "do"); n->b = liste_cmd(e); attend(e, "done");
        return n;
    }
    if (est(e, "for")) {
        prend(e); n = noeud(N_POUR, NULL, NULL);
        if (voir(e) != T_MOT) { erreur(e, "nom attendu apres for"); return n; }
        n->nom = e->mot; prend(e); sauts(e);
        if (est(e, "in")) { prend(e); while (voir(e) == T_MOT) { pousse(&n->mots, e->mot); prend(e); } }
        else n->sans_in = 1;
        if (voir(e) == T_PV) prend(e);
        sauts(e); attend(e, "do"); n->b = liste_cmd(e); attend(e, "done");
        return n;
    }
    if (est(e, "case")) {
        prend(e); n = noeud(N_CAS, NULL, NULL);
        if (voir(e) != T_MOT) { erreur(e, "mot attendu apres case"); return n; }
        n->nom = e->mot; prend(e); sauts(e); attend(e, "in"); sauts(e);
        struct cas **p = &n->cas;
        while (!e->erreur && !est(e, "esac")) {
            struct cas *k = alloue(sizeof *k);
            if (voir(e) == T_PO) prend(e);
            for (;;) {
                if (voir(e) != T_MOT) { erreur(e, "motif attendu"); return n; }
                pousse(&k->motifs, e->mot); prend(e);
                if (voir(e) != T_TUBE) break;
                prend(e);
            }
            if (voir(e) != T_PF) { erreur(e, "\")\" attendu"); return n; }
            prend(e);
            k->corps = liste_cmd(e);
            *p = k; p = &k->suiv;
            if (voir(e) != T_DPV) break;
            prend(e); sauts(e);
        }
        sauts(e); attend(e, "esac");
        return n;
    }
    return NULL;
}
/* le premier mot d'une commande est-il un alias ? son texte prend sa place dans la ligne */
static void developpe_alias(struct entree *e)
{
    while (voir(e) == T_MOT) {
        struct alias *a = cherche_alias(e->mot);
        if (!a || e->nactifs == 16) return;
        for (int i = 0; i < e->nactifs; i++) if (!strcmp(e->actifs[i].nom, a->nom) && e->pos <= e->actifs[i].fin) return;
        struct tampon t = { 0 };
        ajoute_s(&t, "");
        for (size_t i = 0; i < e->pos; i++) ajoute(&t, e->l.s[i]);
        ajoute_s(&t, a->val);
        for (size_t i = e->pos; i < e->l.n; i++) ajoute(&t, e->l.s[i]);
        size_t l = strlen(a->val);
        for (int i = 0; i < e->nactifs; i++) if (e->actifs[i].fin >= e->pos) e->actifs[i].fin += l;
        e->actifs[e->nactifs].nom = a->nom; e->actifs[e->nactifs++].fin = e->pos + l;
        free(e->l.s); e->l = t;
        free(e->mot); e->avance = 0;
    }
}
static struct noeud *commande(struct entree *e)
{
    developpe_alias(e);
    struct noeud *n = composee(e);
    if (n) { while (!e->erreur && redirection(e, n)) { } return n; }
    n = noeud(N_CMD, NULL, NULL);
    for (;;) {
        if (redirection(e, n)) continue;
        if (voir(e) == T_MOT) {
            pousse(&n->mots, e->mot); prend(e);
            if (n->mots.n == 1 && voir(e) == T_PO) {             /* nom() corps */
                prend(e);
                if (voir(e) != T_PF) { erreur(e, "\")\" attendu"); return n; }
                prend(e); sauts(e);
                struct noeud *f = noeud(N_FONCTION, composee(e), NULL);
                if (!f->a) erreur(e, "corps de fonction attendu");
                else while (redirection(e, f->a)) { }
                f->nom = n->mots.v[0];
                return f;
            }
            continue;
        }
        break;
    }
    if (!n->mots.n && !n->redirs) erreur(e, "commande attendue");
    return n;
}
static struct noeud *tube(struct entree *e)
{
    int non = 0;
    while (est(e, "!")) { prend(e); non = !non; }
    struct noeud *n = commande(e);
    if (voir(e) == T_TUBE) { prend(e); sauts(e); n = noeud(N_TUBE, n, tube(e)); }
    return non ? noeud(N_NON, n, NULL) : n;
}
static struct noeud *et_ou(struct entree *e)
{
    struct noeud *n = tube(e);
    while (!e->erreur && (voir(e) == T_ETET || voir(e) == T_OUOU)) {
        int t = voir(e) == T_ETET ? N_ET : N_OU;
        prend(e); sauts(e);
        n = noeud(t, n, tube(e));
    }
    return n;
}
static int fin_de_liste(struct entree *e)
{
    int j = voir(e);
    if (j == T_FIN || j == T_PF || j == T_DPV) return 1;
    return j == T_MOT && (est(e, "then") || est(e, "else") || est(e, "elif") || est(e, "fi") || est(e, "do") || est(e, "done") || est(e, "esac") || est(e, "}"));
}
static struct noeud *liste_cmd(struct entree *e)
{
    struct noeud *tout = NULL;
    sauts(e);
    while (!e->erreur && !fin_de_liste(e)) {
        struct noeud *n = et_ou(e);
        int j = voir(e);
        if (j == T_ET) n = noeud(N_FOND, n, NULL);
        tout = tout ? noeud(N_SUITE, tout, n) : n;
        if (j != T_PV && j != T_ET && j != T_NL) break;
        prend(e); sauts(e);
    }
    return tout;
}
/* une ligne complete de commandes (avec ses suites) ; 0 a la fin de l'entree */
static int analyse_ligne(struct entree *e, struct noeud **res)
{
    struct noeud *tout = NULL;
    e->premiere = 1; e->erreur = 0; *res = NULL; e->nactifs = 0;
    if (voir(e) == T_FIN) return 0;
    while (!e->erreur && voir(e) != T_NL && voir(e) != T_FIN) {
        struct noeud *n = et_ou(e);
        int j = voir(e);
        if (j == T_ET) n = noeud(N_FOND, n, NULL);
        tout = tout ? noeud(N_SUITE, tout, n) : n;
        if (j == T_PV || j == T_ET) prend(e);
        else if (j != T_NL && j != T_FIN) erreur(e, "symbole inattendu");
    }
    if (e->erreur) { statut = 2; e->pos = e->l.n; e->avance = 0; e->ndocs = 0; return 1; }
    if (voir(e) == T_NL) prend(e);
    *res = tout;
    return 1;
}

/* ---------- expansion ---------- */
enum { CITE = 1, DECOUPE = 2, COUPURE = 4 };
struct champ { struct tampon t, f; int vide_cite; };
static void met(struct champ *c, char x, int drapeau) { ajoute(&c->t, x); ajoute(&c->f, (char)(drapeau + 1)); }
static void met_s(struct champ *c, const char *s, int d) { while (s && *s) met(c, *s++, d); }
static void developpe(const char *s, struct champ *c, int guill, int doc);
static void execute(struct noeud *n);
static void execute_texte(const char *s);
static void quitte(int st);

static char *simple(const char *mot)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    ajoute_s(&c.t, ""); developpe(mot, &c, 0, 0);
    free(c.f.s);
    return c.t.s;
}
/* motif pour fnmatch : les caracteres cites sont proteges par \ */
static char *motif(const char *mot)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    struct tampon m = { 0 };
    ajoute_s(&m, ""); developpe(mot, &c, 0, 0);
    for (size_t i = 0; i < c.t.n; i++) {
        if ((c.f.s[i] - 1) & CITE && strchr("*?[]\\", c.t.s[i])) ajoute(&m, '\\');
        ajoute(&m, c.t.s[i]);
    }
    free(c.t.s); free(c.f.s);
    return m.s;
}
static long arith_expr(const char **p, int niveau, int *err);
static void blancs(const char **p) { while (**p == ' ' || **p == '\t' || **p == '\n') (*p)++; }
static long arith_primaire(const char **p, int *err)
{
    blancs(p);
    if (**p == '(') { (*p)++; long v = arith_expr(p, 0, err); blancs(p); if (**p == ')') (*p)++; else *err = 1; return v; }
    if (**p == '-') { (*p)++; return -arith_primaire(p, err); }
    if (**p == '+') { (*p)++; return arith_primaire(p, err); }
    if (**p == '!') { (*p)++; return !arith_primaire(p, err); }
    if (**p == '~') { (*p)++; return ~arith_primaire(p, err); }
    if (isdigit(**p)) { char *f; long v = strtol(*p, &f, 0); *p = f; return v; }
    if (isalpha(**p) || **p == '_') {
        char nom[64]; int k = 0;
        while ((isalnum(**p) || **p == '_') && k < 63) nom[k++] = *(*p)++;
        nom[k] = 0;
        blancs(p);
        const char *v = lit_var(nom);
        long x = v ? strtol(v, 0, 0) : 0;
        char op = **p, op2 = op ? (*p)[1] : 0;
        if ((op == '=' && op2 != '=') || (strchr("+-*/%", op) && op && op2 == '=')) {
            *p += op == '=' ? 1 : 2;
            long d = arith_expr(p, 0, err);
            if ((op == '/' || op == '%') && !d) { *err = 1; return 0; }
            x = op == '=' ? d : op == '+' ? x + d : op == '-' ? x - d : op == '*' ? x * d : op == '/' ? x / d : x % d;
            char num[24]; snprintf(num, sizeof num, "%ld", x); pose_var(nom, num, 0);
        }
        return x;
    }
    *err = 1;
    return 0;
}
static long arith_expr(const char **p, int niveau, int *err)
{
    static const struct { const char *op; int niv; } ops[] = {
        { "||", 1 }, { "&&", 2 }, { "==", 6 }, { "!=", 6 }, { "<=", 7 }, { ">=", 7 }, { "<<", 8 }, { ">>", 8 },
        { "|", 3 }, { "^", 4 }, { "&", 5 }, { "<", 7 }, { ">", 7 }, { "+", 9 }, { "-", 9 }, { "*", 10 }, { "/", 10 }, { "%", 10 } };
    long v = arith_primaire(p, err);
    for (;;) {
        blancs(p);
        if (**p == '?' && niveau == 0) {
            (*p)++;
            long a = arith_expr(p, 0, err); blancs(p);
            if (**p != ':') { *err = 1; return 0; }
            (*p)++;
            long b = arith_expr(p, 0, err);
            v = v ? a : b;
            continue;
        }
        int i = 0, n = sizeof ops / sizeof *ops;
        while (i < n && strncmp(*p, ops[i].op, strlen(ops[i].op))) i++;
        if (i == n || ops[i].niv <= niveau) return v;
        const char *o = ops[i].op;
        *p += strlen(o);
        long d = arith_expr(p, ops[i].niv, err);
        if (!strcmp(o, "||")) v = v || d;
        else if (!strcmp(o, "&&")) v = v && d;
        else if (!strcmp(o, "==")) v = v == d;
        else if (!strcmp(o, "!=")) v = v != d;
        else if (!strcmp(o, "<=")) v = v <= d;
        else if (!strcmp(o, ">=")) v = v >= d;
        else if (!strcmp(o, "<<")) v <<= d;
        else if (!strcmp(o, ">>")) v >>= d;
        else if (*o == '|') v |= d;
        else if (*o == '^') v ^= d;
        else if (*o == '&') v &= d;
        else if (*o == '<') v = v < d;
        else if (*o == '>') v = v > d;
        else if (*o == '+') v += d;
        else if (*o == '-') v -= d;
        else if (*o == '*') v *= d;
        else if (!d) { *err = 1; return 0; }
        else v = *o == '/' ? v / d : v % d;
    }
}
static void substitue_commande(const char *cmd, struct champ *c, int guill)
{
    int t[2];
    nsubst++;
    if (pipe(t)) { perror("pipe"); return; }
    pid_t p = fork();
    if (p == 0) {
        close(t[0]); dup2(t[1], 1); if (t[1] != 1) close(t[1]);
        sous_shell = 1; interactif = 0; pieges[0] = 0;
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
        if (*nom == '-') { snprintf(num, 24, "%s%s%s%s", interactif ? "i" : "", opt_e ? "e" : "", opt_x ? "x" : "", opt_u ? "u" : ""); return num; }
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
        char ouvre = *s, ferme = ouvre == '(' ? ')' : '}';
        const char *f = s + 1; int prof = 1; char q = 0;
        struct mots_case mc = { { 0 }, 0, 0 };
        for (; *f; f++) {
            if (*f == '\\' && q != '\'' && f[1]) { f++; continue; }
            if (q) { if (*f == q) q = 0; continue; }
            if (*f == '\'' || *f == '"') q = *f;
            else if (*f == ouvre) prof++;
            else if (*f == ferme) { suit_case(&mc, *f); if (!(ouvre == '(' && prof == 1 && mc.prof) && !--prof) break; }
            if (!q && *f != ferme) suit_case(&mc, *f);
        }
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
            if (op == '-') { if (absent) developpe(p, c, guill, 0); else met_s(c, v, d); }
            else if (op == '+') { if (!absent) developpe(p, c, guill, 0); }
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
static void developpe(const char *s, struct champ *c, int guill, int doc)
{
    if (!guill && !doc && *s == '~' && (!s[1] || s[1] == '/')) { const char *h = lit_var("HOME"); if (h) { met_s(c, h, CITE); s++; } }
    while (*s) {
        if (*s == '$' && s[1]) { s = dollar(s + 1, c, guill || doc); continue; }
        if (*s == '`') {
            struct tampon t = { 0 }; ajoute_s(&t, ""); s++;
            while (*s && *s != '`') { if (*s == '\\' && s[1] && strchr("`\\$", s[1])) s++; ajoute(&t, *s++); }
            if (*s) s++;
            substitue_commande(t.s, c, guill || doc); free(t.s);
            continue;
        }
        if (*s == '\\') {
            if (s[1] == '\n') { s += 2; continue; }
            if (s[1] && ((!guill && !doc) || strchr(doc ? "$`\\" : "$`\"\\", s[1]))) { met(c, s[1], CITE); s += 2; continue; }
            met(c, *s++, CITE);
            continue;
        }
        if (!doc && *s == '"') {
            const char *f = ++s; struct tampon t = { 0 }; ajoute_s(&t, "");
            /* repere le guillemet fermant sans s'arreter dans $( ) ou ${ } */
            int prof = 0;
            while (*f && (prof || *f != '"')) {
                if (*f == '\\' && f[1]) { ajoute(&t, *f++); }
                else if (*f == '$' && (f[1] == '(' || f[1] == '{')) { ajoute(&t, *f++); prof++; }
                else if (prof && (*f == ')' || *f == '}')) prof--;
                ajoute(&t, *f++);
            }
            if (c->vide_cite >= 0) c->vide_cite = 1;
            developpe(t.s, c, 1, 0);
            free(t.s);
            s = *f ? f + 1 : f;
            continue;
        }
        if (!guill && !doc && *s == '\'') {
            s++;
            if (c->vide_cite >= 0) c->vide_cite = 1;
            while (*s && *s != '\'') met(c, *s++, CITE);
            if (*s) s++;
            continue;
        }
        met(c, *s++, guill || doc ? CITE : 0);
    }
}
/* ---------- champs et jokers ---------- */
static int trie(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void ajoute_champ(struct liste *res, const char *s, const char *f, size_t n)
{
    int joker = 0;
    for (size_t i = 0; i < n; i++) if (!((f[i] - 1) & CITE) && strchr("*?[", s[i])) joker = 1;
    if (joker && !opt_f) {
        struct tampon m = { 0 }; ajoute_s(&m, "");
        for (size_t i = 0; i < n; i++) { if ((f[i] - 1) & CITE && strchr("*?[]\\", s[i])) ajoute(&m, '\\'); ajoute(&m, s[i]); }
        char *barre = strrchr(m.s, '/'), dir[PATH_MAX] = ".";
        const char *dernier = barre ? barre + 1 : m.s;
        if (barre) {
            int k = 0;
            for (char *p = m.s; p <= barre && k < PATH_MAX - 1; p++) { if (*p == '\\' && p < barre) p++; dir[k++] = *p; }
            dir[k] = 0;
        }
        int debut = res->n;
        DIR *d = opendir(dir); struct dirent *e;
        while (d && (e = readdir(d))) {
            if (e->d_name[0] == '.' && dernier[0] != '.') continue;
            if (fnmatch(dernier, e->d_name, 0)) continue;
            struct tampon t = { 0 }; ajoute_s(&t, barre ? dir : ""); ajoute_s(&t, e->d_name);
            pousse(res, t.s);
        }
        if (d) closedir(d);
        free(m.s);
        if (res->n > debut) { qsort(res->v + debut, res->n - debut, sizeof *res->v, trie); return; }
    }
    pousse(res, copie(s, n));
}
static void champs(const char *mot, struct liste *res)
{
    struct champ c = { { 0 }, { 0 }, 0 };
    ajoute_s(&c.t, ""); ajoute_s(&c.f, "");
    developpe(mot, &c, 0, 0);
    const char *ifs = lit_var("IFS"); if (!ifs) ifs = " \t\n";
    size_t debut = 0; int rendu = 0, ouvert = 0;
    for (size_t i = 0; i <= c.t.n; i++) {
        int d = i < c.t.n ? c.f.s[i] - 1 : 0;
        int sep = i == c.t.n || (d & COUPURE) || ((d & DECOUPE) && strchr(ifs, c.t.s[i]));
        if (!sep) { ouvert = 1; continue; }
        int blanc = i < c.t.n && !(d & COUPURE) && strchr(" \t\n", c.t.s[i]);
        if (ouvert || (i < c.t.n && !blanc && !(d & COUPURE))) { ajoute_champ(res, c.t.s + debut, c.f.s + debut, i - debut); rendu++; }
        ouvert = 0; debut = i + 1;
    }
    if (!rendu && c.vide_cite > 0) pousse(res, copie("", 0));
    free(c.t.s); free(c.f.s);
}

/* ---------- redirections ---------- */
struct sauve { int fd, copie; struct sauve *suiv; };
static int redirige(struct redir *r, struct sauve **s)
{
    for (; r; r = r->suiv) {
        if (s) {
            struct sauve *v = alloue(sizeof *v);
            v->fd = r->fd; v->copie = fcntl(r->fd, F_DUPFD, 20);
            if (v->copie >= 0) fcntl(v->copie, F_SETFD, FD_CLOEXEC);
            v->suiv = *s; *s = v;
        }
        int fd;
        if (r->type == R_DOC) {
            struct champ c = { { 0 }, { 0 }, 0 };
            ajoute_s(&c.t, "");
            if (r->cite) ajoute_s(&c.t, r->mot); else { developpe(r->mot, &c, 0, 1); }
            char nom[64]; static int no;
            snprintf(nom, sizeof nom, "/tmp/.doc%d-%d", (int)getpid(), no++);
            int e = open(nom, O_WRONLY | O_CREAT | O_TRUNC, 0600);
            if (e < 0) { perror(nom); return -1; }
            write(e, c.t.s, strlen(c.t.s)); close(e);
            fd = open(nom, O_RDONLY); unlink(nom);
            free(c.t.s); free(c.f.s);
        } else {
            char *f = simple(r->mot);
            if (r->type == R_DUP_ENTREE || r->type == R_DUP_SORTIE) {
                if (!strcmp(f, "-")) { close(r->fd); free(f); continue; }
                if (!isdigit(*f) || fcntl(atoi(f), F_GETFD) < 0) { dprintf(2, "sh: %s : descripteur incorrect\n", f); free(f); return -1; }
                dup2(atoi(f), r->fd); free(f); continue;
            }
            struct stat st;
            if (r->type == R_ECRIRE && opt_C) {         /* set -C : un fichier ordinaire existant n'est pas ecrase */
                fd = open(f, O_WRONLY | O_CREAT | O_EXCL, 0666);
                if (fd < 0 && errno == EEXIST && !stat(f, &st)) { if (!S_ISREG(st.st_mode)) fd = open(f, O_WRONLY); else errno = EEXIST; }
            } else fd = r->type == R_LIRE ? open(f, O_RDONLY) : r->type == R_LIRE_ECRIRE ? open(f, O_RDWR | O_CREAT, 0666)
               : open(f, O_WRONLY | O_CREAT | (r->type == R_AJOUTER ? O_APPEND : O_TRUNC), 0666);
            if (fd < 0) perror(f);
            free(f);
        }
        if (fd < 0) return -1;
        if (fd != r->fd) { dup2(fd, r->fd); close(fd); }
    }
    return 0;
}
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
    if (p) { pieges[0] = 0; execute_texte(p); st = statut; }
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
        ok = !stat(y, &s);
        if (!ok) return 0;
        return x[1] == 'e' ? 1 : x[1] == 'f' ? S_ISREG(s.st_mode) : x[1] == 'd' ? S_ISDIR(s.st_mode) : x[1] == 's' ? s.st_size > 0
             : x[1] == 'p' ? S_ISFIFO(s.st_mode) : x[1] == 'c' ? S_ISCHR(s.st_mode) : 0;
    }
    (*i)++;
    return *x != 0;
}
static int test_et(char **a, int *i, int n)
{
    int r = test_primaire(a, i, n);
    while (*i < n && !strcmp(a[*i], "-a")) { (*i)++; int d = test_primaire(a, i, n); r = r && d; }
    return r;
}
static int test_expr(char **a, int *i, int n)
{
    int r = test_et(a, i, n);
    while (*i < n && !strcmp(a[*i], "-o")) { (*i)++; int d = test_et(a, i, n); r = r || d; }
    return r;
}
static const char *echappe(const char *s, int *c)
{
    *c = *s == 'n' ? '\n' : *s == 't' ? '\t' : *s == 'r' ? '\r' : *s == '\\' ? '\\' : *s == 'a' ? 7 : *s == 'b' ? 8 : *s == 'f' ? 12 : *s == 'v' ? 11 : -1;
    if (*s >= '0' && *s <= '7') { int v = 0, k = 0; while (k < 3 && *s >= '0' && *s <= '7') v = v * 8 + *s++ - '0', k++; *c = v; return s; }
    return *c < 0 ? s : s + 1;
}
static int fmt_printf(int ac, char **av)
{
    const char *f = av[1];
    int k = 2, err = 0;
    do {
        int avant = k;
        for (const char *p = f; *p;) {
            if (*p == '\\' && p[1]) { int c; const char *q = echappe(p + 1, &c); if (c < 0) { putchar('\\'); p++; } else { putchar(c); p = q; } continue; }
            if (*p != '%') { putchar(*p++); continue; }
            if (p[1] == '%') { putchar('%'); p += 2; continue; }
            char spec[24], sortie[1100]; int n = 0;
            spec[n++] = *p++;
            while (*p && strchr("-+ #0123456789.", *p) && n < 16) spec[n++] = *p++;
            char t = *p ? *p++ : 0;
            const char *arg = k < ac ? av[k++] : "";
            if (t == 's' || t == 'c' || t == 'b') { spec[n++] = t == 'c' ? 'c' : 's'; spec[n] = 0; if (t == 'c') snprintf(sortie, sizeof sortie, spec, *arg); else snprintf(sortie, sizeof sortie, spec, arg); }
            else if (t && strchr("diouxX", t)) {
                char *fin; long v = strtol(arg, &fin, 0);
                if (*fin) { dprintf(2, "printf: %s : nombre incorrect\n", arg); err = 1; }
                spec[n++] = 'l'; spec[n++] = t; spec[n] = 0; snprintf(sortie, sizeof sortie, spec, v);
            } else { dprintf(2, "printf: format incorrect\n"); return 1; }
            for (char *q = sortie; *q; q++) putchar(*q);
        }
        if (k == avant) break;
    } while (k < ac);
    return err;
}
static int lit_interne(int ac, char **av)
{
    int i = 1, brut = 0;
    if (i < ac && !strcmp(av[i], "-r")) brut = 1, i++;
    struct tampon l = { 0 }; ajoute_s(&l, "");
    char c; ssize_t r;
    while ((r = read(0, &c, 1)) == 1 && c != '\n') {
        if (c == '\\' && !brut) { if (read(0, &c, 1) != 1) break; if (c == '\n') continue; }
        ajoute(&l, c);
    }
    const char *ifs = lit_var("IFS"); if (!ifs) ifs = " \t\n";
    char *p = l.s;
    while (*p && strchr(ifs, *p) && strchr(" \t\n", *p)) p++;
    if (i >= ac) pose_var("REPLY", p, 0);
    for (; i < ac; i++) {
        char *d = p;
        if (i == ac - 1) {
            size_t n = strlen(d);
            while (n && strchr(ifs, d[n - 1]) && strchr(" \t\n", d[n - 1])) d[--n] = 0;
        } else {
            while (*p && !strchr(ifs, *p)) p++;
            if (*p) { *p++ = 0; while (*p && strchr(ifs, *p) && strchr(" \t\n", *p)) p++; }
        }
        pose_var(av[i], d, 0);
    }
    free(l.s);
    return r == 1 ? 0 : 1;
}
static const char *const internes[] = { ":", "true", "false", "cd", "pwd", "exit", "export", "readonly", "unset", "set", "shift", "return",
    "break", "continue", "eval", ".", "exec", "echo", "printf", "test", "[", "read", "local", "trap", "jobs", "fg", "bg", "wait",
    "umask", "command", "type", "history", "alias", "unalias", "getopts", "times", 0 };
static int est_interne(const char *s) { for (int i = 0; internes[i]; i++) if (!strcmp(s, internes[i])) return 1; return 0; }
static int execute_fichier(const char *chemin);
static char *hist[NH]; static int nhist;
static void lance_externe(char **av)
{
    execvp(av[0], av);
    if (errno == ENOENT) { dprintf(2, "%s: commande introuvable\n", av[0]); _exit(127); }
    perror(av[0]); _exit(126);
}
static struct local { char *nom, *val; int existait, niveau; struct local *suiv; } *locales;

/* getopts chaine nom [arguments] : une option par appel, position dans OPTIND */
static int lit_options(int ac, char **av)
{
    static int rang = 1, dernier_ind = 1;
    if (ac < 3) { dprintf(2, "getopts: usage : getopts options nom [arg...]\n"); return 2; }
    const char *opts = av[1], *nom = av[2], *v = lit_var("OPTIND");
    int ind = v ? atoi(v) : 1, silence = opts[0] == ':';
    if (ind < 1) ind = 1;
    if (ind != dernier_ind) rang = 1;
    char **args = ac > 3 ? av + 3 : params; int n = ac > 3 ? ac - 3 : nparams;
    char c[2] = "?", num[16]; int fin = 0;
    const char *a = ind <= n ? args[ind - 1] : NULL;
    if (rang == 1 && (!a || a[0] != '-' || !a[1])) fin = 1;
    else if (rang == 1 && !strcmp(a, "--")) fin = 1, ind++;
    else {
        if (rang >= (int)strlen(a)) rang = 1;
        char o = a[rang++];
        const char *p = o != ':' ? strchr(opts, o) : NULL;
        int reste = a[rang] != 0;
        c[0] = o; retire_var("OPTARG");
        if (!p) {
            c[0] = '?';
            if (silence) { char t[2] = { o, 0 }; pose_var("OPTARG", t, 0); }
            else dprintf(2, "%s: option inconnue -%c\n", nom0, o);
            if (!reste) ind++, rang = 1;
        } else if (p[1] == ':') {
            if (reste) pose_var("OPTARG", a + rang, 0), ind++;
            else if (ind < n) pose_var("OPTARG", args[ind], 0), ind += 2;
            else {
                ind++;
                if (silence) { char t[2] = { o, 0 }; pose_var("OPTARG", t, 0); c[0] = ':'; }
                else c[0] = '?', dprintf(2, "%s: -%c attend un argument\n", nom0, o);
            }
            rang = 1;
        } else if (!reste) ind++, rang = 1;
    }
    if (fin) rang = 1;
    dernier_ind = ind;
    snprintf(num, sizeof num, "%d", ind);
    pose_var("OPTIND", num, 0);
    pose_var(nom, c, 0);
    return fin;
}
static int interne(int ac, char **av)
{
    const char *c = av[0];
    if (!strcmp(c, ":") || !strcmp(c, "true")) return 0;
    if (!strcmp(c, "false")) return 1;
    if (!strcmp(c, "cd")) {
        const char *d = ac > 1 ? av[1] : lit_var("HOME");
        int affiche = d && !strcmp(d, "-");
        if (affiche) d = lit_var("OLDPWD");
        char avant[PATH_MAX], apres[PATH_MAX];
        if (!getcwd(avant, sizeof avant)) avant[0] = 0;
        if (chdir(d && *d ? d : "/")) { perror("cd"); return 1; }
        pose_var("OLDPWD", avant, 0);
        if (getcwd(apres, sizeof apres)) { pose_var("PWD", apres, 0); if (affiche) puts(apres); }
    } else if (!strcmp(c, "pwd")) { char d[PATH_MAX]; if (!getcwd(d, sizeof d)) { perror("pwd"); return 1; } puts(d); }
    else if (!strcmp(c, "exit")) { if (interactif && !sous_shell) puts("exit"); quitte(ac > 1 ? atoi(av[1]) : statut); }
    else if (!strcmp(c, "export") || !strcmp(c, "readonly")) {
        int ro = c[0] == 'r', r = 0;
        if (ac == 1 || !strcmp(av[1], "-p")) {
            for (struct var *v = vars; v; v = v->suiv) if (ro ? v->lecture_seule : v->exportee) printf("%s %s=%s\n", c, v->nom, v->val ? v->val : "");
            return 0;
        }
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            r |= pose_var(av[i], e ? e + 1 : NULL, !ro);
            if (ro) cherche_var(av[i])->lecture_seule = 1;
        }
        return r;
    } else if (!strcmp(c, "unset")) {
        if (ac > 1 && !strcmp(av[1], "-f")) { for (int i = 2; i < ac; i++) for (struct fonction **p = &fonctions; *p; p = &(*p)->suiv) if (!strcmp((*p)->nom, av[i])) { *p = (*p)->suiv; break; } }
        else for (int i = 1; i < ac; i++) if (strcmp(av[i], "-v")) retire_var(av[i]);
    } else if (!strcmp(c, "set")) {
        if (ac == 1) { for (struct var *v = vars; v; v = v->suiv) if (v->val) printf("%s=%s\n", v->nom, v->val); return 0; }
        int i = 1;
        for (; i < ac && (av[i][0] == '-' || av[i][0] == '+'); i++) {
            if (!strcmp(av[i], "--")) { i++; break; }
            int val = av[i][0] == '-';
            static const struct { char c; const char *nom; int *v; } options[] = {
                { 'e', "errexit", &opt_e }, { 'x', "xtrace", &opt_x }, { 'u', "nounset", &opt_u }, { 'f', "noglob", &opt_f },
                { 'C', "noclobber", &opt_C }, { 'a', "allexport", &opt_a }, { 'n', "noexec", &opt_n } };
            for (char *p = av[i] + 1; *p; p++) {
                int k = 0;
                if (*p == 'o') {
                    if (i + 1 >= ac) { for (k = 0; k < 7; k++) printf("%-10s %s\n", options[k].nom, *options[k].v ? "on" : "off"); continue; }
                    i++;
                    while (k < 7 && strcmp(options[k].nom, av[i])) k++;
                } else while (k < 7 && options[k].c != *p) k++;
                if (k == 7) { dprintf(2, "set: option non prise en charge\n"); return 2; }
                *options[k].v = val;
                if (*p == 'o') break;
            }
        }
        if (i < ac || (i > 1 && !strcmp(av[i - 1], "--"))) {
            struct liste l = { 0 };
            for (; i < ac; i++) pousse(&l, copie(av[i], strlen(av[i])));
            params = l.v; nparams = l.n;
        }
    } else if (!strcmp(c, "shift")) {
        int n = ac > 1 ? atoi(av[1]) : 1;
        if (n < 0 || n > nparams) return 1;
        params += n; nparams -= n;
    } else if (!strcmp(c, "return")) { retour = 1; return ac > 1 ? atoi(av[1]) : statut; }
    else if (!strcmp(c, "break") || !strcmp(c, "continue")) {
        int n = ac > 1 ? atoi(av[1]) : 1;
        if (dans_boucle) { if (n < 1) n = 1; if (n > dans_boucle) n = dans_boucle; if (c[0] == 'b') casse = n; else continue_ = n; }
    } else if (!strcmp(c, "eval")) {
        struct tampon t = { 0 }; ajoute_s(&t, "");
        for (int i = 1; i < ac; i++) { if (i > 1) ajoute(&t, ' '); ajoute_s(&t, av[i]); }
        if (!t.s[strspn(t.s, " \t\n")]) statut = 0;
        execute_texte(t.s); free(t.s);
        return statut;
    } else if (!strcmp(c, ".")) {
        if (ac < 2) return 2;
        statut = 0;
        if (execute_fichier(av[1])) { perror(av[1]); if (!interactif) quitte(127); return 127; }
        retour = 0;
        return statut;
    } else if (!strcmp(c, "exec")) { if (ac > 1) { execvp(av[1], av + 1); perror(av[1]); if (!interactif) quitte(127); return 127; } }
    else if (!strcmp(c, "echo")) {
        int i = 1, nl = 1;
        if (i < ac && !strcmp(av[i], "-n")) nl = 0, i++;
        struct tampon t = { 0 }; ajoute_s(&t, "");
        for (int k = i; k < ac; k++) { if (k > i) ajoute(&t, ' '); ajoute_s(&t, av[k]); }
        if (nl) ajoute(&t, '\n');
        int r = write(1, t.s, t.n) != (ssize_t)t.n;
        free(t.s);
        return r;
    } else if (!strcmp(c, "printf")) { if (ac < 2) return 2; return fmt_printf(ac, av); }
    else if (!strcmp(c, "test") || !strcmp(c, "[")) {
        if (c[0] == '[') { if (strcmp(av[ac - 1], "]")) { dprintf(2, "[: ] attendu\n"); return 2; } ac--; }
        int i = 1;
        if (ac == 1) return 1;
        if (ac == 2) return !*av[1];
        int r = test_expr(av, &i, ac);
        if (i != ac) { dprintf(2, "test: expression incorrecte\n"); return 2; }
        return !r;
    } else if (!strcmp(c, "read")) return lit_interne(ac, av);
    else if (!strcmp(c, "local")) {
        if (!dans_fonction) { dprintf(2, "local: hors d'une fonction\n"); return 1; }
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            struct local *l = alloue(sizeof *l);
            const char *v = lit_var(av[i]);
            l->nom = copie(av[i], strlen(av[i])); l->existait = v != NULL; l->val = v ? copie(v, strlen(v)) : NULL;
            l->niveau = dans_fonction; l->suiv = locales; locales = l;
            pose_var(av[i], e ? e + 1 : "", 0);
        }
    } else if (!strcmp(c, "trap")) {
        if (ac == 1) { for (int s = 0; s < NSIG; s++) if (pieges[s]) printf("trap -- '%s' %d\n", pieges[s], s); return 0; }
        int i = 1;
        const char *action = isdigit(*av[1]) ? "-" : av[i++];
        for (; i < ac; i++) {
            int s = nombre_signal(av[i]);
            if (s < 0) { dprintf(2, "trap: %s : signal inconnu\n", av[i]); return 1; }
            free(pieges[s]);
            pieges[s] = strcmp(action, "-") ? copie(action, strlen(action)) : NULL;
            if (s) disposition(s, !pieges[s] ? (interactif && s == SIGINT ? note : SIG_DFL) : *action ? note : SIG_IGN);
        }
    } else if (!strcmp(c, "umask")) {
        if (ac > 1) umask(strtol(av[1], 0, 8));
        else { mode_t m = umask(0); umask(m); printf("%03o\n", m); }
    } else if (!strcmp(c, "jobs")) {
        ramasse();
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid) printf("[%d] %s  %s\n", i + 1, jobs[i].arrete ? "suspendu" : "en cours", jobs[i].cmd);
    } else if (!strcmp(c, "fg") || !strcmp(c, "bg")) {
        struct job *j = choisit(ac > 1 ? av[1] : 0);
        if (!j) { dprintf(2, "sh: pas de travail\n"); return 1; }
        puts(j->cmd); j->arrete = 0;
        if (c[0] == 'f') { if (interactif) tcsetpgrp(0, j->pgid); kill(-j->pgid, SIGCONT); premier_plan(j); return statut; }
        kill(-j->pgid, SIGCONT);
    } else if (!strcmp(c, "wait")) {
        statut = 0;
        if (ac > 1) {
            int st; pid_t p = atoi(av[1]);
            while (waitpid(p, &st, 0) < 0) if (errno != EINTR) return 127;
            return code(st);
        }
        for (int i = 0; i < NJ; i++) if (jobs[i].pgid && !jobs[i].arrete) premier_plan(&jobs[i]);
        if (!interactif) { int st; while (wait(&st) > 0) { } }
        return statut;
    } else if (!strcmp(c, "command") || !strcmp(c, "type")) {
        int voir_ = c[0] == 't', i = 1;
        if (!voir_ && i < ac && !strcmp(av[i], "-v")) voir_ = 2, i++;
        if (!voir_) {
            if (i >= ac) return 0;
            if (est_interne(av[i])) return interne(ac - i, av + i);
            pid_t p = fork(); int st = 0;
            if (p == 0) lance_externe(av + i);
            while (waitpid(p, &st, 0) < 0 && errno == EINTR) { }
            return code(st);
        }
        int r = 0;
        for (; i < ac; i++) {
            char chemin[PATH_MAX] = ""; int trouve = 0;
            if (est_interne(av[i]) || cherche_fonction(av[i])) { if (voir_ == 2) puts(av[i]); else printf("%s : %s\n", av[i], est_interne(av[i]) ? "commande interne" : "fonction"); continue; }
            const char *p = lit_var("PATH"); if (!p) p = "/bin";
            while (*p && !trouve) {
                int k = 0;
                while (*p && *p != ':' && k < PATH_MAX - 2) chemin[k++] = *p++;
                if (*p == ':') p++;
                snprintf(chemin + k, sizeof chemin - k, "/%s", av[i]);
                trouve = !access(chemin, X_OK);
            }
            if (!trouve) { r = 1; if (voir_ != 2) dprintf(2, "%s : introuvable\n", av[i]); }
            else if (voir_ == 2) puts(chemin); else printf("%s est %s\n", av[i], chemin);
        }
        return r;
    } else if (!strcmp(c, "getopts")) return lit_options(ac, av);
    else if (!strcmp(c, "times")) {
        struct tms t; times(&t);
        clock_t v[4] = { t.tms_utime, t.tms_stime, t.tms_cutime, t.tms_cstime };
        for (int i = 0; i < 4; i++) printf("%ldm%ld.%02lds%c", v[i] / 6000, v[i] / 100 % 60, v[i] % 100, i & 1 ? '\n' : ' ');
    } else if (!strcmp(c, "alias")) {
        int r = 0;
        if (ac == 1) for (struct alias *a = aliases; a; a = a->suiv) printf("alias %s='%s'\n", a->nom, a->val);
        for (int i = 1; i < ac; i++) {
            char *e = strchr(av[i], '=');
            if (e) *e = 0;
            struct alias *a = cherche_alias(av[i]);
            if (!e) { if (a) printf("alias %s='%s'\n", a->nom, a->val); else dprintf(2, "alias: %s introuvable\n", av[i]), r = 1; continue; }
            if (!a) { a = alloue(sizeof *a); a->nom = copie(av[i], strlen(av[i])); a->suiv = aliases; aliases = a; }
            a->val = copie(e + 1, strlen(e + 1));
        }
        return r;
    } else if (!strcmp(c, "unalias")) {
        int r = 0;
        if (ac > 1 && !strcmp(av[1], "-a")) aliases = NULL;
        else for (int i = 1; i < ac; i++) {
            struct alias **p = &aliases;
            while (*p && strcmp((*p)->nom, av[i])) p = &(*p)->suiv;
            if (*p) *p = (*p)->suiv; else dprintf(2, "unalias: %s introuvable\n", av[i]), r = 1;
        }
        return r;
    } else if (!strcmp(c, "history")) { for (int i = 0; i < nhist; i++) printf("%4d  %s\n", i + 1, hist[i]); }
    return 0;
}

/* ---------- execution ---------- */
static int affectation(const char *s)
{
    if (!isalpha(*s) && *s != '_') return 0;
    while (isalnum(*s) || *s == '_') s++;
    return *s == '=';
}
static void affecte(const char *mot, int exporte)
{
    const char *e = strchr(mot, '=');
    char *nom = copie(mot, e - mot), *val = simple(e + 1);
    if (pose_var(nom, val, exporte) && !interactif) quitte(2);
    free(nom); free(val);
}
static void appelle(struct fonction *f, int ac, char **av)
{
    char **ap = params; int an = nparams, boucle = dans_boucle;
    params = av + 1; nparams = ac - 1; dans_fonction++; dans_boucle = 0;
    execute(f->corps);
    retour = 0;
    while (locales && locales->niveau == dans_fonction) {
        struct local *l = locales; locales = l->suiv;
        if (l->existait) pose_var(l->nom, l->val, 0); else retire_var(l->nom);
        free(l->nom); free(l->val); free(l);
    }
    dans_fonction--; dans_boucle = boucle; params = ap; nparams = an;
}
/* commande simple deja dans le processus voulu ; dans_fils : une commande externe remplace le processus */
static void commande_simple(struct noeud *n, int dans_fils)
{
    int k = 0;
    while (k < n->mots.n && affectation(n->mots.v[k])) k++;
    struct liste av = { 0 };
    int substitutions = nsubst;
    for (int i = k; i < n->mots.n; i++) champs(n->mots.v[i], &av);
    if (opt_x && (av.n || k)) {
        dprintf(2, "+");
        for (int i = 0; i < k; i++) dprintf(2, " %s", n->mots.v[i]);
        for (int i = 0; i < av.n; i++) dprintf(2, " %s", av.v[i]);
        dprintf(2, "\n");
    }
    if (!av.n) {
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 0);
        if (substitutions == nsubst) statut = 0;   /* sinon : celui de $( ) */
        if (n->redirs) { struct sauve *s = 0; if (redirige(n->redirs, &s)) statut = 1; restaure(s); }
        return;
    }
    struct fonction *f = cherche_fonction(av.v[0]);
    if (f || est_interne(av.v[0])) {
        struct sauve *s = 0;
        int reste = !strcmp(av.v[0], "exec") && av.n == 1;
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 0);
        if (redirige(n->redirs, reste ? 0 : &s)) statut = 1;
        else if (f) appelle(f, av.n, av.v);
        else statut = interne(av.n, av.v);
        restaure(s);
    } else if (dans_fils) {
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 1);
        if (redirige(n->redirs, 0)) _exit(1);
        lance_externe(av.v);
    }
}
static int est_externe(struct noeud *n)
{
    if (n->type != N_CMD) return 0;
    int k = 0;
    while (k < n->mots.n && affectation(n->mots.v[k])) k++;
    if (k == n->mots.n) return 0;
    const char *m = n->mots.v[k];
    if (strchr("$`\"'\\", *m)) { struct liste l = { 0 }; champs(m, &l); return l.n && !est_interne(l.v[0]) && !cherche_fonction(l.v[0]); }
    return !est_interne(m) && !cherche_fonction(m);
}
/* lance un travail : chaque element du tube dans son processus */
static void lance(struct noeud *n, int fond)
{
    struct noeud *elem[16]; int ne = 0;
    for (struct noeud *p = n; ne < 16; p = p->b) { if (p->type == N_TUBE) elem[ne++] = p->a; else { elem[ne++] = p; break; } }
    struct job *j = job_libre();
    if (!j) { dprintf(2, "sh: trop de travaux\n"); statut = 1; return; }
    struct tampon t = { 0 }; ajoute_s(&t, ""); decrit(n, &t);
    snprintf(j->cmd, sizeof j->cmd, "%s", t.s); free(t.s);
    j->pgid = 0; j->vivants = 0; j->arrete = 0; j->statut = 0;
    int entree = -1; pid_t ids[16];
    for (int c = 0; c < ne; c++) {
        int tu[2] = { -1, -1 };
        if (c < ne - 1 && pipe(tu)) { perror("pipe"); break; }
        pid_t p = fork();
        if (p < 0) { perror("fork"); if (tu[0] >= 0) { close(tu[0]); close(tu[1]); } break; }
        if (p == 0) {
            if (interactif) {
                setpgid(0, j->pgid);
                if (!fond) tcsetpgrp(0, getpgrp());
                disposition(SIGINT, SIG_DFL); disposition(SIGQUIT, SIG_DFL); disposition(SIGTSTP, SIG_DFL);
                disposition(SIGTTIN, SIG_DFL); disposition(SIGTTOU, SIG_DFL);
                interactif = 0;
            } else if (fond) { disposition(SIGINT, SIG_IGN); disposition(SIGQUIT, SIG_IGN); }
            if (entree >= 0) { dup2(entree, 0); close(entree); }
            if (tu[1] >= 0) { close(tu[0]); dup2(tu[1], 1); close(tu[1]); }
            fils();
            for (int i = 0; i < NJ; i++) jobs[i].pgid = 0;
            if (elem[c]->type == N_CMD) commande_simple(elem[c], 1);
            else if (elem[c]->type == N_SOUS) { if (!redirige(elem[c]->redirs, 0)) execute(elem[c]->a); else statut = 1; }
            else execute(elem[c]);
            quitte(statut);
        }
        if (!j->pgid) j->pgid = interactif ? p : getpgrp();
        if (interactif) setpgid(p, j->pgid);
        ids[j->vivants++] = p; j->dernier = p;
        if (entree >= 0) close(entree);
        if (tu[1] >= 0) close(tu[1]);
        entree = tu[0];
    }
    if (entree >= 0) close(entree);
    if (!j->vivants) { j->pgid = 0; statut = 1; return; }
    if (fond) {
        dernier_fond = j->dernier; statut = 0;
        if (interactif) printf("[%d] %d\n", (int)(j - jobs) + 1, j->dernier);
        else j->pgid = 0;
    } else if (interactif) premier_plan(j);
    else {
        for (int i = 0; i < j->vivants; i++) {
            int st; pid_t p;
            while ((p = waitpid(ids[i], &st, 0)) < 0 && errno == EINTR) verifie_pieges();
            if (p == j->dernier) statut = code(st);
        }
        j->pgid = 0;
    }
}
static int saute(void) { return casse || continue_ || retour; }
/* gere break et continue a la fin d'un tour ; vrai s'il faut sortir de la boucle */
static int fin_de_tour(void)
{
    if (casse) { casse--; return 1; }
    if (continue_ && --continue_) return 1;
    return retour;
}
static int en_condition;
static void teste(struct noeud *n) { en_condition++; execute(n); en_condition--; }
static void sort_si_echec(void) { if (opt_e && statut && !en_condition && !saute()) quitte(statut); }

static void execute(struct noeud *n)
{
    if (!n || saute() || (opt_n && !interactif)) return;
    verifie_pieges();
    if (n->redirs && n->type != N_CMD && n->type != N_SOUS) {
        struct sauve *s = 0; struct redir *r = n->redirs;
        if (redirige(r, &s)) statut = 1;
        else { n->redirs = 0; execute(n); n->redirs = r; }
        restaure(s);
        return;
    }
    switch (n->type) {
    case N_CMD:
        if (est_externe(n)) lance(n, 0); else commande_simple(n, 0);
        sort_si_echec();
        break;
    case N_TUBE: lance(n, 0); sort_si_echec(); break;
    case N_NON: teste(n->a); statut = !statut; break;
    case N_ET: teste(n->a); if (!statut) execute(n->b); break;
    case N_OU: teste(n->a); if (statut) execute(n->b); break;
    case N_SUITE: execute(n->a); execute(n->b); break;
    case N_FOND: lance(n->a, 1); break;
    case N_SOUS: lance(n, 0); sort_si_echec(); break;
    case N_GROUPE:
        execute(n->a); break;
    case N_SI:
        teste(n->a);
        if (saute()) break;
        if (!statut) execute(n->b); else if (n->c) execute(n->c); else statut = 0;
        break;
    case N_TANT: case N_JUSQUA: {
        int dernier = 0;
        dans_boucle++;
        for (;;) {
            teste(n->a);
            if (saute()) { if (fin_de_tour()) break; continue; }
            if ((n->type == N_TANT) != (statut == 0)) break;
            execute(n->b); dernier = statut;
            if (fin_de_tour()) break;
            if (recu[SIGINT] && interactif) break;
        }
        dans_boucle--; statut = dernier;
        break;
    }
    case N_POUR: {
        struct liste l = { 0 };
        if (n->sans_in) for (int i = 0; i < nparams; i++) pousse(&l, params[i]);
        else for (int i = 0; i < n->mots.n; i++) champs(n->mots.v[i], &l);
        if (!l.n) statut = 0;
        dans_boucle++;
        for (int i = 0; i < l.n; i++) {
            pose_var(n->nom, l.v[i], 0);
            execute(n->b);
            if (fin_de_tour()) break;
            if (recu[SIGINT] && interactif) break;
        }
        dans_boucle--;
        break;
    }
    case N_CAS: {
        char *m = simple(n->nom);
        int trouve = 0;
        for (struct cas *k = n->cas; k; k = k->suiv) {
            int ok = 0;
            for (int i = 0; i < k->motifs.n && !ok; i++) { char *p = motif(k->motifs.v[i]); ok = !fnmatch(p, m, 0); free(p); }
            if (ok) { trouve = 1; if (k->corps) execute(k->corps); else statut = 0; break; }
        }
        if (!trouve) statut = 0;
        free(m);
        break;
    }
    case N_FONCTION: {
        struct fonction *f = cherche_fonction(n->nom);
        if (!f) { f = alloue(sizeof *f); f->nom = copie(n->nom, strlen(n->nom)); f->suiv = fonctions; fonctions = f; }
        f->corps = n->a; statut = 0;
        break;
    }
    }
    verifie_pieges();
}
static void execute_entree(struct entree *e)
{
    struct noeud *n;
    while (!retour && analyse_ligne(e, &n)) {
        execute(n);
        if (e->erreur && !interactif) quitte(2);
    }
}
static void execute_texte(const char *s)
{
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = -1; e.texte = s;
    execute_entree(&e);
}
static int execute_fichier(const char *chemin)
{
    int fd = open(chemin, O_RDONLY);
    if (fd < 0) return -1;
    int haut = fcntl(fd, F_DUPFD, 10);
    if (haut >= 0) { close(fd); fd = haut; fcntl(fd, F_SETFD, FD_CLOEXEC); }
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = fd;
    execute_entree(&e);
    close(fd);
    return 0;
}

/* ---------- edition de ligne ---------- */
static const char *invite_courante = "";
static void redessine(const char *l, int n, int pos, int *affiche, int *ou)
{
    for (int i = 0; i < *ou; i++) write(1, "\b", 1);
    write(1, l, n);
    int efface = *affiche > n ? *affiche - n : 0;
    for (int i = 0; i < efface; i++) write(1, " ", 1);
    for (int i = n + efface; i > pos; i--) write(1, "\b", 1);
    *affiche = n; *ou = pos;
}
static void complete(char *l, int *n, int *pos, int cap)
{
    int d = *pos;
    while (d && !strchr(" ;|&<>", l[d - 1])) d--;
    int premier = 1;
    for (int i = d - 1; i >= 0; i--) { if (l[i] != ' ') { premier = strchr(";|&", l[i]) != NULL; break; } }
    char mot[PATH_MAX], dir[PATH_MAX] = ".";
    int lm = *pos - d; if (lm >= PATH_MAX) return;
    memcpy(mot, l + d, lm); mot[lm] = 0;
    char *barre = strrchr(mot, '/');
    const char *debut = barre ? barre + 1 : mot;
    if (barre) { int k = barre - mot + 1; memcpy(dir, mot, k); dir[k] = 0; }
    else if (premier) strcpy(dir, "/bin");
    size_t ld = strlen(debut);
    struct liste trouves = { 0 };
    DIR *r = opendir(dir); struct dirent *e;
    while (r && (e = readdir(r))) {
        if (e->d_name[0] == '.' && debut[0] != '.') continue;
        if (!strncmp(e->d_name, debut, ld)) pousse(&trouves, copie(e->d_name, strlen(e->d_name)));
    }
    if (r) closedir(r);
    if (premier && !barre) for (int i = 0; internes[i]; i++) if (!strncmp(internes[i], debut, ld)) {
        int deja = 0;
        for (int k = 0; k < trouves.n; k++) deja |= !strcmp(trouves.v[k], internes[i]);
        if (!deja) pousse(&trouves, copie(internes[i], strlen(internes[i])));
    }
    if (!trouves.n) { write(1, "\a", 1); goto fin; }
    size_t commun = strlen(trouves.v[0]);
    for (int i = 1; i < trouves.n; i++) { size_t k = 0; while (k < commun && trouves.v[i][k] == trouves.v[0][k]) k++; commun = k; }
    char ajout[PATH_MAX]; int la = 0;
    for (size_t k = ld; k < commun; k++) ajout[la++] = trouves.v[0][k];
    if (trouves.n == 1) {
        char chemin[PATH_MAX]; struct stat s;
        snprintf(chemin, sizeof chemin, "%s%s%s", dir, dir[strlen(dir) - 1] == '/' ? "" : "/", trouves.v[0]);
        ajout[la++] = !stat(chemin, &s) && S_ISDIR(s.st_mode) ? '/' : ' ';
    }
    if (la && *n + la < cap) {
        memmove(l + *pos + la, l + *pos, *n - *pos);
        memcpy(l + *pos, ajout, la);
        *n += la; *pos += la;
    } else if (!la && trouves.n > 1) {
        qsort(trouves.v, trouves.n, sizeof *trouves.v, trie);
        write(1, "\n", 1);
        for (int i = 0; i < trouves.n; i++) printf("%s  ", trouves.v[i]);
        write(1, "\n", 1);
        printf("%s", invite_courante);
        write(1, l, *pos);
    }
fin:
    for (int i = 0; i < trouves.n; i++) free(trouves.v[i]);
    free(trouves.v);
}
/* Ctrl-R : recherche incrementale en remontant l'historique. La ligne trouvee est placee dans l ;
   rend 1 s'il faut l'executer, 0 pour continuer a l'editer. */
static int recherche(char *l, int *n, int cap)
{
    char q[64] = ""; int nq = 0, trouve = -1, depart = nhist - 1, large = 0;
    for (;;) {
        trouve = -1;
        for (int i = depart; nq && i >= 0; i--) if (strstr(hist[i], q)) { trouve = i; break; }
        char t[1200];
        int lt = snprintf(t, sizeof t, "(recherche)`%s': %s", q, trouve >= 0 ? hist[trouve] : "");
        if (lt > (int)sizeof t - 1) lt = sizeof t - 1;
        write(1, "\r", 1); write(1, t, lt);
        for (int i = lt; i < large; i++) write(1, " ", 1);
        for (int i = lt; i < large; i++) write(1, "\b", 1);
        large = lt;
        unsigned char c;
        if (read(0, &c, 1) != 1) c = 7;
        if (c == 18) { if (trouve > 0) depart = trouve - 1; continue; }
        if (c == 127 || c == 8) { if (nq) q[--nq] = 0; depart = nhist - 1; continue; }
        if (c >= 32 && nq < (int)sizeof q - 1) { q[nq++] = c; q[nq] = 0; if (trouve >= 0) depart = trouve; continue; }
        int annule = c == 7 || c == 3;
        if (!annule && trouve >= 0) { *n = strlen(hist[trouve]); if (*n > cap - 1) *n = cap - 1; memcpy(l, hist[trouve], *n); }
        write(1, "\r", 1);
        for (int i = 0; i < large; i++) write(1, " ", 1);
        write(1, "\r", 1);
        if (c == 27) { unsigned char x; read(0, &x, 1); if (x == '[') read(0, &x, 1); }   /* fleche : on garde la ligne */
        return !annule && (c == '\n' || c == '\r');
    }
}
/* 0 : fin de fichier ; -2 : interrompue */
static int edite(char *l, int cap)
{
    struct termios avant, brut;
    if (tcgetattr(0, &avant)) return 0;
    brut = avant; brut.c_lflag &= ~(ICANON | ECHO); brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
    tcsetattr(0, TCSADRAIN, &brut);
    printf("%s", invite_courante);
    int n = 0, pos = 0, affiche = 0, ou = 0, h = nhist, res = 1;
    for (;;) {
        unsigned char c;
        ssize_t r = read(0, &c, 1);
        if (r < 0 && errno == EINTR) { if (recu[SIGINT]) { res = -2; break; } continue; }
        if (r != 1) { res = 0; break; }
        if (c == '\n' || c == '\r') break;
        if (c == 4) { if (!n) { res = 0; break; } if (pos < n) { memmove(l + pos, l + pos + 1, n - pos - 1); n--; } }
        else if (c == 127 || c == 8) { if (pos) { memmove(l + pos - 1, l + pos, n - pos); pos--; n--; } }
        else if (c == 21) { n = pos = 0; }
        else if (c == 11) { n = pos; }
        else if (c == 1) pos = 0;
        else if (c == 5) pos = n;
        else if (c == 9) { redessine(l, n, pos, &affiche, &ou); complete(l, &n, &pos, cap - 1); }
        else if (c == 18) {
            int lance_ = recherche(l, &n, cap);
            pos = n; affiche = ou = 0;
            printf("%s", invite_courante);
            if (lance_) { write(1, l, n); ou = n; break; }
        }
        else if (c == 27) {
            unsigned char a, b;
            if (read(0, &a, 1) != 1 || a != '[' || read(0, &b, 1) != 1) continue;
            if (b == 'D') { if (pos) pos--; }
            else if (b == 'C') { if (pos < n) pos++; }
            else if (b == 'A' || b == 'B') {
                if (b == 'A' && h > 0) h--; else if (b == 'B' && h < nhist) h++; else continue;
                n = 0;
                if (h < nhist) { n = strlen(hist[h]); if (n > cap - 1) n = cap - 1; memcpy(l, hist[h], n); }
                pos = n;
            }
        } else if (c >= 32 && n < cap - 1) {
            memmove(l + pos + 1, l + pos, n - pos);
            l[pos++] = c; n++;
            if (pos == n) { write(1, &c, 1); affiche = n; ou = pos; continue; }
        }
        redessine(l, n, pos, &affiche, &ou);
    }
    if (res == 1) write(1, l + ou, n - ou);
    write(1, "\n", 1);
    tcsetattr(0, TCSADRAIN, &avant);
    l[n] = 0;
    return res;
}
/* ajoute une ligne (avec son saut de ligne) a l'entree e */
static int lit_ligne(struct entree *e, int suite)
{
    if (e->pos >= e->l.n) { e->pos = 0; e->l.n = 0; }
    if (e->texte) {
        if (!*e->texte) return 0;
        while (*e->texte) { ajoute(&e->l, *e->texte); if (*e->texte++ == '\n') break; }
        return 1;
    }
    if (e->fd == 0 && interactif) {
        static char l[1024];
        char inv[PATH_MAX + 16], d[PATH_MAX];
        const char *p = lit_var(suite ? "PS2" : "PS1");
        if (p) snprintf(inv, sizeof inv, "%s", p);
        else if (suite) snprintf(inv, sizeof inv, "> ");
        else snprintf(inv, sizeof inv, "OSP:%s%s ", getcwd(d, sizeof d) ? d : "?", geteuid() ? "$" : "#");
        invite_courante = inv;
        int r;
        while ((r = edite(l, sizeof l)) == -2) {
            recu[SIGINT] = 0; statut = 130; verifie_pieges();
            if (suite) { e->avance = 0; e->erreur = 1; e->ndocs = 0; return 0; }
        }
        if (!r) return 0;
        if (*l && (!nhist || strcmp(hist[nhist - 1], l))) {
            if (nhist == NH) { free(hist[0]); memmove(hist, hist + 1, (NH - 1) * sizeof *hist); nhist--; }
            hist[nhist++] = copie(l, strlen(l));
        }
        ajoute_s(&e->l, l); ajoute(&e->l, '\n');
        return 1;
    }
    /* octet par octet : rien n'est consomme au-dela du saut de ligne */
    char c; ssize_t r; int lu = 0;
    while ((r = read(e->fd, &c, 1)) == 1 || (r < 0 && errno == EINTR)) {
        if (r != 1) continue;
        lu = 1;
        if (c) ajoute(&e->l, c);
        if (c == '\n') break;
    }
    return lu;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    shell_pid = shell_pgid = getpid();
    for (int i = 0; environ[i]; i++) {
        char *e = strchr(environ[i], '=');
        if (!e) continue;
        char *nom = copie(environ[i], e - environ[i]);
        struct var *v = alloue(sizeof *v);
        v->nom = nom; v->val = copie(e + 1, strlen(e + 1)); v->exportee = 1; v->suiv = vars; vars = v;
    }
    if (argc > 0 && argv[0]) nom0 = argv[0];
    params = argv + 1; nparams = 0;
    int i = 1;
    const char *commandes = NULL;
    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (!strcmp(argv[i], "-c")) { if (++i < argc) commandes = argv[i++]; break; }
        for (char *p = argv[i] + 1; *p; p++) { if (*p == 'e') opt_e = 1; else if (*p == 'x') opt_x = 1; else if (*p == 'u') opt_u = 1; else if (*p == 'C') opt_C = 1; else if (*p == 'n') opt_n = 1; else if (*p == 'f') opt_f = 1; }
    }
    if (commandes) {
        if (i < argc) { nom0 = argv[i++]; params = argv + i; nparams = argc - i; }
        execute_texte(commandes);
        quitte(statut);
    }
    if (i < argc) {
        nom0 = argv[i]; params = argv + i + 1; nparams = argc - i - 1;
        if (execute_fichier(argv[i])) { perror(argv[i]); return 127; }
        quitte(statut);
    }
    interactif = isatty(0);
    if (interactif) {
        disposition(SIGINT, note); disposition(SIGQUIT, SIG_IGN); disposition(SIGTSTP, SIG_IGN);
        disposition(SIGTTIN, SIG_IGN); disposition(SIGTTOU, SIG_IGN);
        setpgid(0, 0); shell_pgid = getpgrp(); tcsetpgrp(0, shell_pgid);
    }
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = 0;
    for (;;) {
        struct noeud *n;
        ramasse();
        verifie_pieges();
        recu[SIGINT] = 0; casse = continue_ = retour = 0;
        if (!analyse_ligne(&e, &n)) {
            if (e.erreur) { e.fini = 0; e.pos = e.l.n; e.avance = 0; write(1, "", 0); continue; }
            break;
        }
        execute(n);
        if (e.erreur && !interactif) quitte(2);
    }
    if (interactif) puts("exit");
    quitte(statut);
}
