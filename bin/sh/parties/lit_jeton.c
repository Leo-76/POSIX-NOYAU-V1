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
static struct job { pid_t pgid, dernier; int vivants, arrete, statut; char cmd[64]; pid_t ids[16], proprio; int n, groupe; } jobs[NJ];
/* codes des processus de fond deja ramasses, pour un wait posterieur */
static struct { pid_t pid; int st; } finis[32]; static int fini_suivant;
static int statut, interactif, sous_shell, opt_e, opt_x, opt_u, opt_f, opt_C, opt_a, opt_n, opt_b, opt_h, opt_m;
static struct alias { char *nom, *val; struct alias *suiv; } *aliases;
static struct alias *cherche_alias(const char *n) { for (struct alias *a = aliases; a; a = a->suiv) if (!strcmp(a->nom, n)) return a; return NULL; }
static int nsubst;
static int casse, continue_, retour, dans_boucle, dans_fonction;
static char **params; static int nparams; static const char *nom0 = "sh";
static pid_t shell_pgid, shell_pid, dernier_fond;
static char *pieges[NSIG]; static volatile int recu[NSIG];

static void oublie_memos(void);
static struct var *cherche_var(const char *n) { for (struct var *v = vars; v; v = v->suiv) if (!strcmp(v->nom, n)) return v; return NULL; }
static const char *lit_var(const char *n) { struct var *v = cherche_var(n); return v ? v->val : NULL; }
static int pose_var(const char *n, const char *val, int exporte)
{
    struct var *v = cherche_var(n);
    if (!v) { v = alloue(sizeof *v); v->nom = copie(n, strlen(n)); v->suiv = vars; vars = v; }
    if (v->lecture_seule) { dprintf(2, "sh: %s : lecture seule\n", n); return 1; }
    if (val) { char *c = copie(val, strlen(val)); free(v->val); v->val = c; }
    if (val && !strcmp(n, "PATH")) oublie_memos();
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
/* dans $( ), la ")" d'un motif de case ne ferme rien : on suit les mots case et esac, seulement
   la ou un mot de commande peut se trouver */
struct mots_case { char m[8]; int n, prof, argument; };
static void suit_case(struct mots_case *k, int c)
{
    if (!strchr(" \t\n;&|()<>", c)) { if (k->n < 7) k->m[k->n] = c; k->n++; return; }
    if (k->n) {
        k->m[k->n < 7 ? k->n : 7] = 0;
        if (!k->argument && k->n == 4 && !strcmp(k->m, "case")) k->prof++;
        else if (!k->argument && k->n == 4 && !strcmp(k->m, "esac") && k->prof) k->prof--;
        static const char *const avant[] = { "do", "then", "else", "elif", "if", "while", "until", "{", "!" };
        int suit = 0;
        for (int i = 0; i < 9; i++) if (k->n < 7 && !strcmp(k->m, avant[i])) suit = 1;
        k->argument = !suit;
        k->n = 0;
    }
    if (strchr(";&|()\n", c)) k->argument = 0;
}
/* un document en ligne dans $( ) : son texte ne compte pas pour les parentheses.
   s pointe apres "<<" ; range le mot de fin */
static const char *mot_de_fin(const char *s, char *fin, int max, int *sans_tab)
{
    int n = 0;
    *sans_tab = *s == '-';
    if (*sans_tab) s++;
    while (*s == ' ' || *s == '\t') s++;
    for (; *s && !strchr(" \t\n;&|()<>", *s); s++) if (*s != '\'' && *s != '"' && *s != '\\' && n < max - 1) fin[n++] = *s;
    fin[n] = 0;
    return s;
}
/* apres un $ ou un ` : copie la construction entiere dans le mot */
static void copie_dollar(struct entree *e, struct tampon *t)
{
    int c = car(e);
    if (c != '(' && c != '{') return;
    char ouvre = c, ferme = c == '(' ? ')' : '}';
    ajoute(t, suivant(e));
    struct mots_case k = { { 0 }, 0, 0, 0 };
    char fin_doc[64] = "";
    int sans_tab = 0, arith = ouvre == '(' && car(e) == '(';
    for (int prof = 1; prof;) {
        c = suivant(e);
        if (!c) { erreur(e, "parenthese ou accolade non fermee"); return; }
        ajoute(t, c);
        if (ouvre == '(' && !arith && c == '<' && car(e) == '<') {
            /* le mot de fin est lu ; son corps sera saute a la fin de la ligne */
            struct tampon l = { 0 }; ajoute_s(&l, "");
            ajoute(t, suivant(e));
            while ((c = car(e)) && c != '\n' && c != ')') { ajoute(&l, c); ajoute(t, suivant(e)); }
            mot_de_fin(l.s, fin_doc, sizeof fin_doc, &sans_tab);
            free(l.s);
            continue;
        }
        if (c == '\n' && *fin_doc) {
            struct tampon l = { 0 }; ajoute_s(&l, "");
            while ((c = suivant(e))) {
                ajoute(t, c);
                if (c != '\n') { ajoute(&l, c); continue; }
                if (!strcmp(l.s + (sans_tab ? strspn(l.s, "\t") : 0), fin_doc)) break;
                l.n = 0; l.s[0] = 0;
            }
            free(l.s); *fin_doc = 0;
            suit_case(&k, '\n');
            continue;
        }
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
