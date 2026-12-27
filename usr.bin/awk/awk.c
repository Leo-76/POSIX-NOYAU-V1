/* awk : langage de traitement de texte, interpreteur sur arbre */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include <math.h>
#include <regex.h>
#include <setjmp.h>
#include <time.h>
#include <sys/wait.h>

static const char *fichier_prog = "awk";
static int ligne_prog;
static void meurs(const char *fmt, const char *a)
{
    fflush(stdout);
    fprintf(stderr, "awk: ");
    if (ligne_prog) fprintf(stderr, "ligne %d: ", ligne_prog);
    fprintf(stderr, fmt, a);
    fputc('\n', stderr);
    exit(2);
}
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) meurs("%s", "memoire insuffisante"); return p; }
static void *neuf(size_t n) { return memset(mem(NULL, n), 0, n); }
static char *copie(const char *s, size_t n) { char *d = mem(NULL, n + 1); memcpy(d, s, n); d[n] = 0; return d; }
#define dup_(s) copie(s, strlen(s))
typedef struct { char *p; size_t n, cap; } Texte;
static void ajoute(Texte *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) t->p = mem(t->p, t->cap = (t->n + n) * 2 + 32);
    memcpy(t->p + t->n, s, n); t->n += n; t->p[t->n] = 0;
}
static void chaine(Texte *t, const char *s) { ajoute(t, s, strlen(s)); }
static void car(Texte *t, char c) { ajoute(t, &c, 1); }

/* ========== analyse lexicale ========== */
enum { T_FIN, T_NL = 1, T_NOMBRE, T_CHAINE, T_REGEX, T_NOM, T_APPEL, T_INTERNE, T_MOT, T_OP };
typedef struct { int genre, ligne; char *s; double n; } Jeton;
static const char *src;
static Jeton jt;
static int ligne_lex = 1, operande_avant;
static const char *internes[] = { "length", "substr", "index", "split", "sub", "gsub", "match", "sprintf", "toupper", "tolower", "int",
    "atan2", "cos", "sin", "exp", "log", "sqrt", "rand", "srand", "system", "close", "fflush", 0 };
static const char *reserves[] = { "BEGIN", "END", "if", "else", "while", "for", "do", "break", "continue", "next", "nextfile", "exit",
    "return", "function", "delete", "print", "printf", "getline", "in", 0 };
static void echappe(Texte *t, const char **p)
{
    const char *s = *p;                 /* apres la barre */
    int c = *s ? *s++ : '\\';
    switch (c) {
    case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break; case 'b': c = '\b'; break;
    case 'f': c = '\f'; break; case 'v': c = '\v'; break; case 'a': c = 7; break; case '/': case '"': case '\\': break;
    default:
        if (c >= '0' && c <= '7') { int v = c - '0'; for (int i = 0; i < 2 && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0'; c = v; }
        else car(t, '\\');
    }
    car(t, c);
    *p = s;
}
static void avance(void)
{
    for (;;) {
        while (*src == ' ' || *src == '\t' || *src == '\r') src++;
        if (*src == '\\' && src[1] == '\n') { src += 2; ligne_lex++; continue; }
        if (*src == '#') { while (*src && *src != '\n') src++; continue; }
        break;
    }
    jt.ligne = ligne_lex; ligne_prog = ligne_lex;
    free(jt.s); jt.s = NULL;
    int avant = operande_avant;
    operande_avant = 0;
    if (!*src) { jt.genre = T_FIN; return; }
    if (*src == '\n') { src++; ligne_lex++; jt.genre = T_NL; return; }
    if (isdigit((unsigned char)*src) || (*src == '.' && isdigit((unsigned char)src[1]))) {
        char *f;
        jt.n = strtod(src, &f);
        jt.s = copie(src, f - src); src = f; jt.genre = T_NOMBRE; operande_avant = 1;
        return;
    }
    if (*src == '"') {
        Texte t = { 0 };
        ajoute(&t, "", 0);
        for (src++; *src != '"'; ) {
            if (!*src || *src == '\n') meurs("%s", "chaine non terminee");
            if (*src == '\\') { src++; if (*src == '\n') { src++; ligne_lex++; } else echappe(&t, &src); }
            else car(&t, *src++);
        }
        src++; jt.s = t.p; jt.genre = T_CHAINE; operande_avant = 1;
        return;
    }
    if (*src == '/' && !avant) {
        Texte t = { 0 };
        ajoute(&t, "", 0);
        int crochet = 0;
        for (src++; *src != '/' || crochet; ) {
            if (!*src || *src == '\n') meurs("%s", "expression reguliere non terminee");
            if (*src == '\\' && src[1]) { if (src[1] != '/') car(&t, '\\'); car(&t, src[1]); src += 2; continue; }
            if (*src == '[' && !crochet) { crochet = 1; car(&t, *src++); if (*src == '^') car(&t, *src++); if (*src == ']') car(&t, *src++); continue; }
            if (*src == ']') crochet = 0;
            car(&t, *src++);
        }
        src++; jt.s = t.p; jt.genre = T_REGEX; operande_avant = 1;
        return;
    }
    if (isalpha((unsigned char)*src) || *src == '_') {
        const char *d = src;
        while (isalnum((unsigned char)*src) || *src == '_') src++;
        jt.s = copie(d, src - d);
        for (int i = 0; internes[i]; i++) if (!strcmp(jt.s, internes[i])) { jt.genre = T_INTERNE; jt.n = i; return; }
        for (int i = 0; reserves[i]; i++) if (!strcmp(jt.s, reserves[i])) { jt.genre = T_MOT; return; }
        jt.genre = *src == '(' ? T_APPEL : T_NOM;
        operande_avant = jt.genre == T_NOM;
        return;
    }
    static const char *ops[] = { "**=", ">>", "&&", "||", "==", "!=", "<=", ">=", "++", "--", "+=", "-=", "*=", "/=", "%=", "^=", "!~", "**",
        "{", "}", "(", ")", "[", "]", ";", ",", "+", "-", "*", "/", "%", "^", "!", ">", "<", "|", "?", ":", "~", "$", "=", 0 };
    for (int i = 0; ops[i]; i++) {
        size_t l = strlen(ops[i]);
        if (strncmp(src, ops[i], l)) continue;
        src += l;
        jt.genre = T_OP;
        jt.s = dup_(!strcmp(ops[i], "**") ? "^" : !strcmp(ops[i], "**=") ? "^=" : ops[i]);
        operande_avant = !strcmp(jt.s, ")") || !strcmp(jt.s, "]") || ((!strcmp(jt.s, "++") || !strcmp(jt.s, "--")) && avant);
        return;
    }
    meurs("caractere inattendu : %s", copie(src, 1));
}
static int est(const char *s) { return (jt.genre == T_OP || jt.genre == T_MOT) && !strcmp(jt.s, s); }
static int accepte(const char *s) { if (!est(s)) return 0; avance(); return 1; }
static void exige(const char *s) { if (!accepte(s)) meurs("« %s » attendu", s); }
static void sauts(void) { while (jt.genre == T_NL) avance(); }

/* ========== arbre ========== */
enum { N_NOMBRE, N_CHAINE, N_REGEX, N_VAR, N_ELEM, N_CHAMP, N_AFF, N_PREINC, N_POSTINC, N_NEG, N_PLUS, N_NON, N_BIN, N_CMP, N_ET, N_OU,
    N_COND, N_CAT, N_MATCH, N_DANS, N_GETLINE, N_APPEL, N_INTERNE, N_LISTE,
    S_EXPR, S_PRINT, S_PRINTF, S_SI, S_TANTQUE, S_FAIRE, S_POUR, S_POURDANS, S_BLOC, S_NEXT, S_NEXTFILE, S_EXIT, S_BREAK, S_CONTINUE, S_RETURN, S_DELETE };
typedef struct noeud {
    int genre, op, ligne, var;          /* var : indice de la variable */
    int local;
    double n;
    char *s;
    regex_t *re;
    struct noeud *a, *b, *c, *d, *suite;
} Noeud;
typedef struct fonction { char *nom; int np; char **params; Noeud *corps; struct fonction *s; } Fonction;
static Fonction *fonctions, *courante;
typedef struct regle { int genre; Noeud *motif, *fin, *action; int active; struct regle *s; } Regle;
static Regle *debut, *fin_, *regles;

/* les variables globales sont numerotees a l'analyse */
static char **noms_glob;
static int nglob;
static int globale(const char *n)
{
    for (int i = 0; i < nglob; i++) if (!strcmp(noms_glob[i], n)) return i;
    noms_glob = mem(noms_glob, (nglob + 1) * sizeof *noms_glob);
    noms_glob[nglob] = dup_(n);
    return nglob++;
}
static Noeud *noeud(int g, Noeud *a, Noeud *b)
{
    Noeud *n = neuf(sizeof *n);
    n->genre = g; n->a = a; n->b = b; n->ligne = jt.ligne;
    return n;
}
static void variable(Noeud *n, const char *nom)
{
    if (courante) for (int i = 0; i < courante->np; i++) if (!strcmp(courante->params[i], nom)) { n->local = 1; n->var = i; return; }
    n->var = globale(nom);
}
static regex_t *compile(const char *s)
{
    regex_t *r = neuf(sizeof *r);
    if (regcomp(r, s, REG_EXTENDED)) meurs("expression reguliere incorrecte : %s", s);
    return r;
}

static Noeud *expression(void), *affectation(void), *conditionnelle(void), *unaire(void), *instruction(void);
static int sans_sup;                /* dans print : ">" redirige */
static int commence_expression(void)
{
    if (jt.genre == T_NOMBRE || jt.genre == T_CHAINE || jt.genre == T_NOM || jt.genre == T_APPEL || jt.genre == T_INTERNE) return 1;
    return est("$") || est("(") || est("!") || est("++") || est("--");
}
static int est_place(Noeud *n) { return n->genre == N_VAR || n->genre == N_ELEM || n->genre == N_CHAMP; }
static Noeud *entre_parentheses(void)
{
    int garde = sans_sup;
    sans_sup = 0;
    Noeud *n = expression();
    sans_sup = garde;
    return n;
}
static Noeud *liste_expressions(const char *fin)
{
    Noeud tete = { 0 }, *f = &tete;
    int garde = sans_sup;
    sans_sup = 0;
    sauts();
    if (!est(fin)) do { sauts(); f = f->suite = affectation(); } while (accepte(","));
    sauts();
    exige(fin);
    sans_sup = garde;
    return tete.suite;
}
static Noeud *primaire(void)
{
    Noeud *n;
    if (jt.genre == T_NOMBRE) { n = noeud(N_NOMBRE, 0, 0); n->n = jt.n; avance(); return n; }
    if (jt.genre == T_CHAINE) { n = noeud(N_CHAINE, 0, 0); n->s = dup_(jt.s); avance(); return n; }
    if (jt.genre == T_REGEX) { n = noeud(N_REGEX, 0, 0); n->re = compile(jt.s); avance(); return n; }
    if (jt.genre == T_NOM) {
        char *nom = dup_(jt.s);
        avance();
        n = noeud(N_VAR, 0, 0);
        variable(n, nom);
        if (accepte("[")) {
            n->genre = N_ELEM;
            n->a = liste_expressions("]");
            if (!n->a) meurs("%s", "indice vide");
        }
        return n;
    }
    if (jt.genre == T_APPEL) {
        n = noeud(N_APPEL, 0, 0); n->s = dup_(jt.s);
        avance(); exige("(");
        n->a = liste_expressions(")");
        return n;
    }
    if (jt.genre == T_INTERNE) {
        n = noeud(N_INTERNE, 0, 0); n->op = jt.n;
        avance();
        if (accepte("(")) n->a = liste_expressions(")");
        else if (strcmp(internes[n->op], "length")) meurs("« ( » attendu apres %s", internes[n->op]);
        return n;
    }
    if (accepte("(")) {
        n = entre_parentheses();
        if (est(",")) {                         /* (i, j) in tableau */
            n = noeud(N_LISTE, n, 0);
            Noeud *f = n->a;
            while (accepte(",")) { sauts(); f = f->suite = entre_parentheses(); }
        }
        exige(")");
        if (n->genre != N_LISTE) { Noeud *p = noeud(N_PLUS, n, 0); p->op = 'p'; return p; }
        return n;
    }
    if (accepte("$")) {
        Noeud *a;
        if (accepte("++")) a = noeud(N_PREINC, primaire(), 0), a->op = 1;
        else if (accepte("--")) a = noeud(N_PREINC, primaire(), 0), a->op = -1;
        else a = primaire();
        return noeud(N_CHAMP, a, 0);
    }
    if (accepte("getline")) {
        n = noeud(N_GETLINE, 0, 0);
        if (jt.genre == T_NOM || est("$")) n->a = primaire();
        if (accepte("<")) { n->op = '<'; n->b = primaire(); }
        return n;
    }
    meurs("syntaxe : « %s » inattendu", jt.genre == T_NL ? "fin de ligne" : jt.s ? jt.s : "fin");
    return NULL;
}
static Noeud *postfixe(void)
{
    Noeud *n = primaire();
    if (est_place(n) && (est("++") || est("--"))) {
        Noeud *p = noeud(N_POSTINC, n, 0);
        p->op = est("++") ? 1 : -1;
        avance();
        return p;
    }
    return n;
}
static Noeud *puissance(void)
{
    if (accepte("++")) { Noeud *n = noeud(N_PREINC, unaire(), 0); n->op = 1; return n; }
    if (accepte("--")) { Noeud *n = noeud(N_PREINC, unaire(), 0); n->op = -1; return n; }
    Noeud *n = postfixe();
    if (accepte("^")) { n = noeud(N_BIN, n, unaire()); n->op = '^'; }
    return n;
}
static Noeud *unaire(void)
{
    if (accepte("!")) return noeud(N_NON, unaire(), 0);
    if (accepte("-")) return noeud(N_NEG, unaire(), 0);
    if (accepte("+")) return noeud(N_PLUS, unaire(), 0);
    return puissance();
}
static Noeud *terme(void)
{
    Noeud *n = unaire();
    while (est("*") || est("/") || est("%")) {
        int op = jt.s[0];
        avance();
        n = noeud(N_BIN, n, unaire()); n->op = op;
    }
    return n;
}
static Noeud *somme(void)
{
    Noeud *n = terme();
    while (est("+") || est("-")) {
        int op = jt.s[0];
        avance();
        n = noeud(N_BIN, n, terme()); n->op = op;
    }
    return n;
}
static Noeud *concatenation(void)
{
    Noeud *n = somme();
    while (commence_expression()) n = noeud(N_CAT, n, somme());
    /* commande | getline [var] */
    while (!sans_sup && est("|")) {
        avance();
        exige("getline");
        Noeud *g = noeud(N_GETLINE, 0, n);
        g->op = '|';
        if (jt.genre == T_NOM || est("$")) g->a = primaire();
        n = g;
    }
    return n;
}
static Noeud *comparaison(void)
{
    Noeud *n = concatenation();
    static const char *o[] = { "<", "<=", "==", "!=", ">", ">=" };
    for (int i = 0; i < 6; i++) if (est(o[i]) && !(sans_sup && i == 4)) {
        avance();
        n = noeud(N_CMP, n, concatenation()); n->op = i;
        break;
    }
    return n;
}
static Noeud *correspondance(void)
{
    Noeud *n = comparaison();
    while (est("~") || est("!~")) {
        int non = jt.s[0] == '!';
        avance();
        n = noeud(N_MATCH, n, comparaison()); n->op = non;
    }
    return n;
}
static Noeud *appartenance(void)
{
    Noeud *n = correspondance();
    while (accepte("in")) {
        if (jt.genre != T_NOM) meurs("%s", "nom de tableau attendu apres in");
        Noeud *t = noeud(N_DANS, n->genre == N_LISTE ? n->a : n, 0);
        variable(t, jt.s);
        avance();
        n = t;
    }
    return n;
}
static Noeud *et(void) { Noeud *n = appartenance(); while (accepte("&&")) { sauts(); n = noeud(N_ET, n, appartenance()); } return n; }
static Noeud *ou(void) { Noeud *n = et(); while (accepte("||")) { sauts(); n = noeud(N_OU, n, et()); } return n; }
static Noeud *conditionnelle(void)
{
    Noeud *n = ou();
    if (accepte("?")) {
        sauts();
        Noeud *c = noeud(N_COND, n, affectation());
        sauts(); exige(":"); sauts();
        c->c = affectation();
        return c;
    }
    return n;
}
static Noeud *affectation(void)
{
    Noeud *n = conditionnelle();
    static const char *o[] = { "=", "+=", "-=", "*=", "/=", "%=", "^=" };
    for (int i = 0; i < 7; i++) if (est(o[i])) {
        /* "a && x = 1" : l'affectation porte sur la derniere place */
        Noeud **p = &n;
        while (!est_place(*p) && ((*p)->genre == N_ET || (*p)->genre == N_OU || (*p)->genre == N_NON || (*p)->genre == N_CMP)) p = (*p)->genre == N_NON ? &(*p)->a : &(*p)->b;
        if (!est_place(*p)) meurs("%s", "on ne peut pas affecter cette expression");
        avance();
        Noeud *a = noeud(N_AFF, *p, affectation()); a->op = o[i][0];
        *p = a;
        return n;
    }
    return n;
}
static Noeud *expression(void) { return affectation(); }

static Noeud *bloc(void)
{
    exige("{");
    Noeud *b = noeud(S_BLOC, 0, 0), tete = { 0 }, *f = &tete;
    for (;;) {
        while (jt.genre == T_NL || est(";")) avance();
        if (accepte("}")) break;
        f = f->suite = instruction();
    }
    b->a = tete.suite;
    return b;
}
static void fin_instruction(void)
{
    if (accepte(";") || jt.genre == T_NL) { sauts(); return; }
    if (!est("}")) meurs("« ; » attendu avant « %s »", jt.s ? jt.s : "fin");
}
static Noeud *simple(void)
{
    Noeud *n;
    if (est("print") || est("printf")) {
        n = noeud(est("print") ? S_PRINT : S_PRINTF, 0, 0);
        avance();
        Noeud tete = { 0 }, *f = &tete;
        sans_sup = 1;
        if (!(est(";") || est("}") || est(">") || est(">>") || est("|") || jt.genre == T_NL || jt.genre == T_FIN)) {
            Noeud *e = affectation();
            if (e->genre == N_LISTE) f->suite = e->a;          /* print (a, b) */
            else {
                if (e->genre == N_PLUS && e->op == 'p') e = e->a;
                f = f->suite = e;
                while (accepte(",")) { sauts(); f = f->suite = affectation(); }
            }
        }
        sans_sup = 0;
        n->a = tete.suite;
        if (est(">") || est(">>") || est("|")) {
            n->op = est(">") ? '>' : est(">>") ? 'a' : '|';
            avance();
            n->b = concatenation();
        }
        return n;
    }
    if (accepte("delete")) {
        if (jt.genre != T_NOM) meurs("%s", "nom de tableau attendu apres delete");
        n = noeud(S_DELETE, 0, 0);
        variable(n, jt.s);
        avance();
        if (accepte("[")) n->a = liste_expressions("]");
        return n;
    }
    return noeud(S_EXPR, expression(), 0);
}
static Noeud *corps(void)
{
    sauts();
    if (accepte(";")) { sauts(); return noeud(S_BLOC, 0, 0); }
    return instruction();
}
static Noeud *instruction(void)
{
    Noeud *n;
    sauts();
    if (est("{")) { n = bloc(); sauts(); return n; }
    if (accepte("if")) {
        exige("(");
        n = noeud(S_SI, expression(), 0);
        exige(")");
        n->b = corps();
        while (jt.genre == T_NL || est(";")) avance();
        if (accepte("else")) n->c = corps();
        return n;
    }
    if (accepte("while")) {
        exige("(");
        n = noeud(S_TANTQUE, expression(), 0);
        exige(")");
        n->b = corps();
        return n;
    }
    if (accepte("do")) {
        n = noeud(S_FAIRE, 0, 0);
        n->b = corps();
        while (jt.genre == T_NL || est(";")) avance();
        exige("while"); exige("(");
        n->a = expression();
        exige(")");
        fin_instruction();
        return n;
    }
    if (accepte("for")) {
        exige("(");
        Noeud *init = NULL;
        if (!est(";")) init = simple();
        if (init && init->genre == S_EXPR && init->a->genre == N_DANS && est(")")) {
            avance();
            n = noeud(S_POURDANS, init->a, 0);
            if (init->a->a->genre != N_VAR) meurs("%s", "for (variable in tableau)");
            n->b = corps();
            return n;
        }
        n = noeud(S_POUR, init, 0);
        exige(";"); sauts();
        if (!est(";")) n->c = expression();
        exige(";"); sauts();
        if (!est(")")) n->d = simple();
        exige(")");
        n->b = corps();
        return n;
    }
    if (accepte("break")) n = noeud(S_BREAK, 0, 0);
    else if (accepte("continue")) n = noeud(S_CONTINUE, 0, 0);
    else if (accepte("next")) n = noeud(S_NEXT, 0, 0);
    else if (accepte("nextfile")) n = noeud(S_NEXTFILE, 0, 0);
    else if (est("exit") || est("return")) {
        int r = est("return");
        if (r && !courante) meurs("%s", "return hors d'une fonction");
        n = noeud(r ? S_RETURN : S_EXIT, 0, 0);
        avance();
        if (!(est(";") || est("}") || jt.genre == T_NL || jt.genre == T_FIN)) n->a = expression();
    } else n = simple();
    fin_instruction();
    return n;
}
static void programme(void)
{
    avance();
    for (;;) {
        while (jt.genre == T_NL || est(";")) avance();
        if (jt.genre == T_FIN) break;
        if (accepte("function")) {
            if (jt.genre != T_NOM && jt.genre != T_APPEL) meurs("%s", "nom de fonction attendu");
            Fonction *f = neuf(sizeof *f);
            f->nom = dup_(jt.s);
            avance(); exige("(");
            while (jt.genre == T_NOM || jt.genre == T_APPEL) {
                f->params = mem(f->params, (f->np + 1) * sizeof *f->params);
                f->params[f->np++] = dup_(jt.s);
                avance();
                if (!accepte(",")) break;
                sauts();
            }
            exige(")"); sauts();
            f->s = fonctions; fonctions = f;
            courante = f; f->corps = bloc(); courante = NULL;
            continue;
        }
        Regle *r = neuf(sizeof *r);
        Regle **ou_ = &regles;
        if (accepte("BEGIN")) { ou_ = &debut; r->action = bloc(); }
        else if (accepte("END")) { ou_ = &fin_; r->action = bloc(); }
        else {
            if (!est("{")) {
                r->motif = expression();
                if (accepte(",")) { sauts(); r->fin = expression(); }
            }
            if (est("{")) r->action = bloc();
            else if (!r->motif) meurs("%s", "regle vide");
            else if (jt.genre != T_NL && jt.genre != T_FIN && !est(";")) meurs("fin de regle attendue avant « %s »", jt.s);
        }
        while (*ou_) ou_ = &(*ou_)->s;
        *ou_ = r;
    }
}

/* ========== valeurs ========== */
enum { V_NUL, V_NOMBRE, V_CHAINE, V_NUMERIQUE };      /* V_NUMERIQUE : chaine lue qui a l'air d'un nombre */
typedef struct { int genre; double n; char *s; } Val;
static const char *convfmt(void);
static void libere(Val *v) { free(v->s); v->s = NULL; v->genre = V_NUL; }
static Val nombre(double n) { return (Val){ V_NOMBRE, n, NULL }; }
static Val texte_pris(char *s) { return (Val){ V_CHAINE, 0, s }; }
static Val texte(const char *s) { return texte_pris(dup_(s)); }
static int ressemble(const char *s, double *n)
{
    while (isspace((unsigned char)*s)) s++;
    if (!*s) return 0;
    const char *p = s + (*s == '+' || *s == '-');
    if (!isdigit((unsigned char)*p) && *p != '.') return 0;
    char *f;
    *n = strtod(s, &f);
    if (f == s) return 0;
    while (isspace((unsigned char)*f)) f++;
    return !*f;
}
static Val lu(const char *s, size_t l)          /* champ, getline, -v, ARGV, ENVIRON, split */
{
    Val v = { V_CHAINE, 0, copie(s, l) };
    if (ressemble(v.s, &v.n)) v.genre = V_NUMERIQUE;
    return v;
}
static double num(const Val *v)
{
    if (v->genre == V_NOMBRE || v->genre == V_NUMERIQUE) return v->n;
    if (!v->s) return 0;
    const char *s = v->s;
    while (isspace((unsigned char)*s)) s++;
    const char *p = s + (*s == '+' || *s == '-');
    return isdigit((unsigned char)*p) || *p == '.' ? strtod(s, NULL) : 0;
}
static char *forme_nombre(double n, const char *fmt)
{
    char t[512];
    if (isfinite(n) && n == floor(n)) snprintf(t, sizeof t, "%.0f", n == 0 ? 0 : n);
    else snprintf(t, sizeof t, fmt, n);
    return dup_(t);
}
static const char *str(Val *v)
{
    if (!v->s) v->s = v->genre == V_NOMBRE ? forme_nombre(v->n, convfmt()) : dup_("");
    return v->s;
}
static Val duplique(const Val *v) { Val r = *v; if (v->s) r.s = dup_(v->s); if (r.genre == V_NOMBRE) free(r.s), r.s = NULL; return r; }

/* ---------- tableaux ---------- */
typedef struct elem { char *cle; Val v; struct elem *s; } Elem;
typedef struct { Elem **t; int cap, n; } Tableau;
static unsigned hache(const char *s) { unsigned h = 0; while (*s) h = h * 31 + (unsigned char)*s++; return h; }
static Elem *element(Tableau *t, const char *cle, int cree)
{
    if (t->cap) for (Elem *e = t->t[hache(cle) % t->cap]; e; e = e->s) if (!strcmp(e->cle, cle)) return e;
    if (!cree) return NULL;
    if (t->n >= t->cap * 2) {
        int cap = t->cap ? t->cap * 4 : 16;
        Elem **n = neuf(cap * sizeof *n);
        for (int i = 0; i < t->cap; i++) for (Elem *e = t->t[i], *s; e; e = s) { s = e->s; unsigned h = hache(e->cle) % cap; e->s = n[h]; n[h] = e; }
        free(t->t); t->t = n; t->cap = cap;
    }
    Elem *e = neuf(sizeof *e);
    e->cle = dup_(cle);
    unsigned h = hache(cle) % t->cap;
    e->s = t->t[h]; t->t[h] = e; t->n++;
    return e;
}
static void supprime(Tableau *t, const char *cle)
{
    if (!t->cap) return;
    for (Elem **p = &t->t[hache(cle) % t->cap]; *p; p = &(*p)->s)
        if (!strcmp((*p)->cle, cle)) { Elem *e = *p; *p = e->s; free(e->cle); free(e->v.s); free(e); t->n--; return; }
}
static void vide(Tableau *t)
{
    for (int i = 0; i < t->cap; i++) for (Elem *e = t->t[i], *s; e; e = s) { s = e->s; free(e->cle); free(e->v.s); free(e); }
    free(t->t); t->t = NULL; t->cap = t->n = 0;
}

/* ---------- variables ---------- */
/* une case devient scalaire ou tableau a son premier emploi */
typedef struct var { Val v; Tableau *t; int scalaire; struct var *origine; } Var;
static Var *glob, *loc;
static Var *var_de(Noeud *n) { return n->local ? &loc[n->var] : &glob[n->var]; }
static Tableau *tableau_de(Var *x)
{
    if (x->scalaire) meurs("%s", "scalaire employe comme tableau");
    if (!x->t) {
        if (x->origine) x->t = tableau_de(x->origine);
        else x->t = neuf(sizeof *x->t);
    }
    return x->t;
}
static Val *scalaire(Var *x)
{
    if (x->t) meurs("%s", "tableau employe comme scalaire");
    x->scalaire = 1;
    return &x->v;
}

/* ---------- enregistrement et champs ---------- */
static int V_FS, V_RS, V_OFS, V_ORS, V_OFMT, V_CONVFMT, V_SUBSEP, V_NR, V_NF, V_FNR, V_FILENAME, V_ARGC, V_ARGV, V_ENVIRON, V_RSTART, V_RLENGTH;
static const char *convfmt(void) { Val *v = &glob[V_CONVFMT].v; return v->genre == V_NOMBRE ? "%.6g" : v->s ? v->s : "%.6g"; }
static const char *gs(int i) { return str(&glob[i].v); }
static void met(int i, Val v) { libere(&glob[i].v); glob[i].v = v; }
static Val rec0;
static Val *champs;
static int nf, cap_champs, champs_faits = 1, rec_faux;
static void place_champs(int n)
{
    if (n >= cap_champs) {
        int c = n * 2 + 16;
        champs = mem(champs, c * sizeof *champs);
        memset(champs + cap_champs, 0, (c - cap_champs) * sizeof *champs);
        cap_champs = c;
    }
}
static regex_t *re_dyn(const char *s)
{
    static struct { char *s; regex_t re; } cache[32];
    static int tour;
    for (int i = 0; i < 32; i++) if (cache[i].s && !strcmp(cache[i].s, s)) return &cache[i].re;
    int i = tour++ % 32;
    if (cache[i].s) { regfree(&cache[i].re); free(cache[i].s); cache[i].s = NULL; }
    if (regcomp(&cache[i].re, s, REG_EXTENDED)) meurs("expression reguliere incorrecte : %s", s);
    cache[i].s = dup_(s);
    return &cache[i].re;
}
/* decoupe s selon fs et appelle pose(i, debut, longueur) ; rend le nombre de champs */
static int decoupe(const char *s, const char *fs, regex_t *re, void (*pose)(void *, int, const char *, size_t), void *ctx)
{
    int n = 0;
    if (!*s) return 0;
    if (!re && !strcmp(fs, " ")) {
        for (;;) {
            while (*s == ' ' || *s == '\t' || *s == '\n') s++;
            if (!*s) break;
            const char *d = s;
            while (*s && *s != ' ' && *s != '\t' && *s != '\n') s++;
            pose(ctx, ++n, d, s - d);
        }
        return n;
    }
    int paragraphe = !*gs(V_RS);
    if (!re && !*fs) { while (*s) pose(ctx, ++n, s++, 1); return n; }
    if (!re && !fs[1]) {
        const char *d = s;
        for (;; s++) if (!*s || *s == *fs || (paragraphe && *s == '\n')) { pose(ctx, ++n, d, s - d); if (!*s) break; d = s + 1; }
        return n;
    }
    if (!re) re = re_dyn(fs);
    const char *d = s, *p = s;
    regmatch_t m;
    while (*p && !regexec(re, p, 1, &m, p == s ? 0 : REG_NOTBOL)) {
        if (m.rm_eo == 0) { p++; continue; }
        if (m.rm_eo == m.rm_so) { p += m.rm_so + 1; continue; }
        pose(ctx, ++n, d, p + m.rm_so - d);
        d = p += m.rm_eo;
    }
    pose(ctx, ++n, d, strlen(d));
    return n;
}
static void pose_champ(void *ctx, int i, const char *s, size_t l)
{
    (void)ctx;
    place_champs(i);
    libere(&champs[i]);
    champs[i] = lu(s, l);
}
static char *fs_du_record;          /* FS au moment de la lecture */
static void fais_champs(void)
{
    if (champs_faits) return;
    champs_faits = 1;
    nf = decoupe(str(&rec0), fs_du_record ? fs_du_record : " ", NULL, pose_champ, NULL);
}
static void nouveau_record(Val v)
{
    libere(&rec0); rec0 = v;
    champs_faits = 0; rec_faux = 0;
    free(fs_du_record); fs_du_record = dup_(gs(V_FS));
}
static void refais_record(void)
{
    if (!rec_faux) return;
    rec_faux = 0;
    Texte t = { 0 };
    ajoute(&t, "", 0);
    for (int i = 1; i <= nf; i++) { if (i > 1) chaine(&t, gs(V_OFS)); chaine(&t, str(&champs[i])); }
    libere(&rec0);
    rec0 = lu(t.p, t.n);
    free(t.p);
}
static void change_nf(int n)
{
    fais_champs();
    if (n < 0) meurs("%s", "NF negatif");
    place_champs(n);
    for (int i = nf + 1; i <= n; i++) { libere(&champs[i]); champs[i] = texte(""); }
    nf = n;
    rec_faux = 1;
}
static Val champ(int i)
{
    if (i < 0) meurs("%s", "numero de champ negatif");
    if (!i) { refais_record(); return duplique(&rec0); }
    fais_champs();
    if (i > nf) return texte("");
    return duplique(&champs[i]);
}
static void change_champ(int i, Val v)
{
    if (i < 0) meurs("%s", "numero de champ negatif");
    if (!i) { char *s = dup_(str(&v)); Val x = lu(s, strlen(s)); free(s); libere(&v); nouveau_record(x); return; }
    fais_champs();
    if (i > nf) change_nf(i);
    libere(&champs[i]); champs[i] = v;
    rec_faux = 1;
}

/* ---------- fichiers et commandes ---------- */
typedef struct flux { char *nom; int genre; FILE *f; struct flux *s; } Flux;      /* genre : '>' '|' '<' 'p' */
static Flux *flux;
static FILE *ouvre(const char *nom, int genre)
{
    for (Flux *x = flux; x; x = x->s)
        if (!strcmp(x->nom, nom) && (x->genre == genre || (genre == 'a' && x->genre == '>') )) return x->f;
    FILE *f;
    fflush(stdout);
    if (genre == '>' || genre == 'a') f = !strcmp(nom, "/dev/stdout") ? stdout : !strcmp(nom, "/dev/stderr") ? stderr : fopen(nom, genre == '>' ? "w" : "a");
    else if (genre == '<') f = !strcmp(nom, "-") || !strcmp(nom, "/dev/stdin") ? stdin : fopen(nom, "r");
    else f = popen(nom, genre == '|' ? "w" : "r");
    if (!f) return NULL;
    Flux *x = neuf(sizeof *x);
    x->nom = dup_(nom); x->genre = genre == 'a' ? '>' : genre; x->f = f; x->s = flux; flux = x;
    return f;
}
static int ferme_un(Flux *x)
{
    if (x->f == stdin || x->f == stdout || x->f == stderr) return fflush(x->f);
    if (x->genre == '|' || x->genre == 'p') { int r = pclose(x->f); return r == -1 ? -1 : WIFEXITED(r) ? WEXITSTATUS(r) : 256 + WTERMSIG(r); }
    return fclose(x->f) ? -1 : 0;
}
static int ferme(const char *nom)
{
    int r = -1;
    for (Flux **p = &flux; *p; ) {
        Flux *x = *p;
        if (strcmp(x->nom, nom)) { p = &x->s; continue; }
        r = ferme_un(x);
        *p = x->s; free(x->nom); free(x);
    }
    return r;
}
static void vide_tout(void)
{
    fflush(stdout);
    for (Flux *x = flux; x; x = x->s) if (x->genre == '>' || x->genre == '|') fflush(x->f);
}
/* lit un enregistrement selon RS ; 0 a la fin, -1 en cas d'erreur */
static int lit_record(FILE *f, Texte *t)
{
    const char *rs = gs(V_RS);
    t->n = 0;
    ajoute(t, "", 0);
    int c, sep = *rs;
    if (!sep) {                                 /* paragraphes */
        while ((c = getc(f)) == '\n') { }
        if (c == EOF) return ferror(f) ? -1 : 0;
        for (; c != EOF; c = getc(f)) {
            if (c == '\n') {
                int d = getc(f);
                if (d == '\n') { while ((d = getc(f)) == '\n') { } if (d != EOF) ungetc(d, f); return 1; }
                if (d == EOF) return 1;
                ungetc(d, f);
            }
            car(t, c);
        }
        return 1;
    }
    while ((c = getc(f)) != EOF && c != (unsigned char)sep) car(t, c);
    if (c == EOF && !t->n) return ferror(f) ? -1 : 0;
    return 1;
}

/* ---------- fichiers d'entree ---------- */
static FILE *entree;
static int indice_arg = 1, lu_fichier;
static int affectation_ligne(const char *s);
static int limite_globales;
static int fichier_suivant(void)
{
    for (;;) {
        int argc = num(&glob[V_ARGC].v);
        if (indice_arg >= argc) {
            if (lu_fichier) return 0;
            lu_fichier = 1;
            entree = stdin;
            met(V_FILENAME, texte("-"));
        } else {
            char cle[16];
            snprintf(cle, sizeof cle, "%d", indice_arg++);
            Elem *e = element(glob[V_ARGV].t, cle, 0);
            const char *a = e ? str(&e->v) : "";
            if (!*a || affectation_ligne(a)) continue;
            entree = !strcmp(a, "-") ? stdin : fopen(a, "r");
            if (!entree) meurs("impossible d'ouvrir %s", a);
            lu_fichier = 1;
            met(V_FILENAME, lu(a, strlen(a)));
        }
        met(V_FNR, nombre(0));
        return 1;
    }
}
static void ferme_entree(void) { if (entree && entree != stdin) fclose(entree); entree = NULL; }
static int lit_principal(Texte *t)
{
    for (;;) {
        if (!entree && !fichier_suivant()) return 0;
        int r = lit_record(entree, t);
        if (r > 0) { met(V_NR, nombre(num(&glob[V_NR].v) + 1)); met(V_FNR, nombre(num(&glob[V_FNR].v) + 1)); return 1; }
        ferme_entree();
    }
}

/* ========== execution ========== */
enum { X_NORMAL, X_BREAK, X_CONTINUE, X_NEXT, X_NEXTFILE, X_EXIT, X_RETURN };
static Val retour;
static int code_sortie, profondeur;
static jmp_buf vers_exit;
static Val evalue(Noeud *n);
static int execute(Noeud *n);
static int vrai(Noeud *n)
{
    if (n->genre == N_REGEX) { refais_record(); return !regexec(n->re, str(&rec0), 0, NULL, 0); }
    Val v = evalue(n);
    int r = v.genre == V_NOMBRE || v.genre == V_NUMERIQUE ? v.n != 0 : v.s && *v.s;
    libere(&v);
    return r;
}
static double valeur_num(Noeud *n) { Val v = evalue(n); double r = num(&v); libere(&v); return r; }
static char *valeur_str(Noeud *n) { Val v = evalue(n); str(&v); return v.s; }
static regex_t *regex_de(Noeud *n)
{
    if (n->genre == N_REGEX) return n->re;
    char *s = valeur_str(n);
    regex_t *r = re_dyn(s);
    free(s);
    return r;
}
static char *indice(Noeud *liste)
{
    Texte t = { 0 };
    ajoute(&t, "", 0);
    for (Noeud *e = liste; e; e = e->suite) {
        char *s = valeur_str(e);
        if (e != liste) chaine(&t, gs(V_SUBSEP));
        chaine(&t, s);
        free(s);
    }
    return t.p;
}
/* une place : variable, element ou champ */
typedef struct { Val *v; int champ; } Place;
static Place place(Noeud *n)
{
    if (n->genre == N_CHAMP) {
        int i = (int)valeur_num(n->a);
        return (Place){ NULL, i };
    }
    if (n->genre == N_ELEM) {
        char *k = indice(n->a);
        Val *v = &element(tableau_de(var_de(n)), k, 1)->v;
        free(k);
        return (Place){ v, 0 };
    }
    return (Place){ scalaire(var_de(n)), 0 };
}
static Val prends(Place p, Noeud *n)
{
    if (!p.v) return champ(p.champ);
    if (n->genre == N_VAR && !n->local && n->var == V_NF) { fais_champs(); return nombre(nf); }
    return duplique(p.v);
}
static void range(Place p, Noeud *n, Val v)
{
    if (!p.v) { change_champ(p.champ, v); return; }
    libere(p.v); *p.v = v;
    if (n->genre == N_VAR && !n->local && n->var == V_NF) change_nf((int)num(p.v));
}
static double calcule(int op, double a, double b)
{
    switch (op) {
    case '+': return a + b; case '-': return a - b; case '*': return a * b;
    case '/': if (b == 0) meurs("%s", "division par zero"); return a / b;
    case '%': if (b == 0) meurs("%s", "division par zero"); return fmod(a, b);
    default: return pow(a, b);
    }
}
static void formate(Texte *r, const char *f, Noeud *args)
{
    while (*f) {
        if (*f != '%') { car(r, *f++); continue; }
        if (f[1] == '%') { car(r, '%'); f += 2; continue; }
        char spec[64];
        int n = 0;
        const char *d = f;
        spec[n++] = *f++;
        while (*f && strchr("-+ #0", *f) && n < 20) spec[n++] = *f++;
        for (int k = 0; k < 2; k++) {
            if (*f == '*') {
                if (!args) meurs("%s", "printf : arguments manquants");
                n += snprintf(spec + n, sizeof spec - n, "%d", (int)valeur_num(args));
                args = args->suite; f++;
            } else while (isdigit((unsigned char)*f) && n < 40) spec[n++] = *f++;
            if (k == 0 && *f == '.') spec[n++] = *f++; else break;
        }
        while (*f == 'l' || *f == 'h' || *f == 'L') f++;
        int c = *f;
        if (!c || !strchr("diouxXeEfFgGaAcs", c)) { ajoute(r, d, f - d); continue; }
        f++;
        if (!args) meurs("%s", "printf : arguments manquants");
        Val v = evalue(args);
        args = args->suite;
        char *t = NULL;
        if (c == 's') {
            spec[n++] = 's'; spec[n] = 0;
            const char *s = str(&v);
            size_t cap = strlen(s) + 512;
            t = mem(NULL, cap); snprintf(t, cap, spec, s);
        } else if (c == 'c') {
            spec[n++] = 'c'; spec[n] = 0;
            int x = v.genre == V_NOMBRE || v.genre == V_NUMERIQUE ? (int)v.n : (unsigned char)str(&v)[0];
            t = mem(NULL, 512); snprintf(t, 512, spec, x);
            if (!x && n == 2) car(r, 0);
        } else if (strchr("diouxX", c)) {
            spec[n++] = 'l'; spec[n++] = 'l'; spec[n++] = c; spec[n] = 0;
            t = mem(NULL, 512); snprintf(t, 512, spec, (long long)num(&v));
        } else {
            spec[n++] = c; spec[n] = 0;
            t = mem(NULL, 1024); snprintf(t, 1024, spec, num(&v));
        }
        chaine(r, t);
        free(t);
        libere(&v);
    }
}
static int compare(Noeud *na, Noeud *nb, int op)
{
    Val a = evalue(na), b = evalue(nb);
    int r;
    if ((a.genre == V_CHAINE) || (b.genre == V_CHAINE)) r = strcoll(str(&a), str(&b));
    else { double x = num(&a), y = num(&b); r = x < y ? -1 : x > y; }
    libere(&a); libere(&b);
    switch (op) { case 0: return r < 0; case 1: return r <= 0; case 2: return r == 0; case 3: return r != 0; case 4: return r > 0; default: return r >= 0; }
}
/* sub et gsub */
static int remplace(Noeud *args, int global)
{
    if (!args || !args->suite) meurs("%s", "sub : deux arguments au moins");
    regex_t *re = regex_de(args);
    char *par = valeur_str(args->suite);
    Noeud *cible = args->suite->suite;
    static Noeud tout, zero = { .genre = N_NOMBRE };
    tout.genre = N_CHAMP; tout.a = &zero;
    if (!cible) cible = &tout;
    if (cible->genre == N_PLUS && cible->op == 'p') cible = cible->a;
    if (!est_place(cible)) meurs("%s", "sub : la cible doit etre une variable ou un champ");
    Place p = place(cible);
    Val v = prends(p, cible);
    const char *s = str(&v), *debut_ = s;
    Texte r = { 0 };
    ajoute(&r, "", 0);
    int n = 0;
    regmatch_t m;
    const char *fin_prec = NULL;
    while (!regexec(re, s, 1, &m, s == debut_ ? 0 : REG_NOTBOL)) {
        const char *a = s + m.rm_so, *b = s + m.rm_eo;
        if (a == b && a == fin_prec) {          /* pas de vide juste apres un motif */
            if (!*s) break;
            car(&r, *s++);
            continue;
        }
        ajoute(&r, s, a - s);
        for (const char *q = par; *q; q++) {
            if (*q == '&') ajoute(&r, a, b - a);
            else if (*q == '\\' && (q[1] == '&' || q[1] == '\\')) car(&r, *++q);
            else car(&r, *q);
        }
        n++;
        fin_prec = b;
        if (!global) { s = b; break; }
        if (a == b) { if (!*b) { s = b; break; } car(&r, *b); s = b + 1; }
        else s = b;
    }
    chaine(&r, s);
    if (n) range(p, cible, texte(r.p));
    free(r.p); free(par); libere(&v);
    return n;
}
static void pose_split(void *ctx, int i, const char *s, size_t l)
{
    char k[16];
    snprintf(k, sizeof k, "%d", i);
    Elem *e = element(ctx, k, 1);
    libere(&e->v);
    e->v = lu(s, l);
}
static Val interne(Noeud *n)
{
    Noeud *a = n->a, *b = a ? a->suite : NULL;
    int na = 0;
    for (Noeud *x = a; x; x = x->suite) na++;
    static const int mini[] = { 0, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 0, 0, 1, 1, 0 };
    if (na < mini[n->op]) meurs("%s : arguments manquants", internes[n->op]);
    const char *nom = internes[n->op];
    if (!strcmp(nom, "length")) {
        if (!a) { refais_record(); return nombre(strlen(str(&rec0))); }
        if (a->genre == N_VAR) {
            Var *x = var_de(a);
            if (x->t || (x->origine && x->origine->t)) return nombre(tableau_de(x)->n);
        }
        char *s = valeur_str(a);
        Val r = nombre(strlen(s));
        free(s);
        return r;
    }
    if (!strcmp(nom, "substr")) {
        char *s = valeur_str(a);
        double l = strlen(s), d = floor(valeur_num(b)), k = b->suite ? floor(valeur_num(b->suite)) : l;
        if (d < 1) d = 1;
        double f = b->suite ? d + k : l + 1;
        if (f > l + 1) f = l + 1;
        Val r = d < f ? texte_pris(copie(s + (int)d - 1, (int)(f - d))) : texte("");
        free(s);
        return r;
    }
    if (!strcmp(nom, "index")) {
        char *s = valeur_str(a), *t = valeur_str(b);
        const char *p = strstr(s, t);
        Val r = nombre(p ? p - s + 1 : 0);
        free(s); free(t);
        return r;
    }
    if (!strcmp(nom, "split")) {
        char *s = valeur_str(a);
        if (b->genre != N_VAR) meurs("%s", "split : le deuxieme argument est un tableau");
        Tableau *t = tableau_de(var_de(b));
        vide(t);
        Noeud *c = b->suite;
        int k;
        if (c && c->genre == N_REGEX) k = decoupe(s, "", c->re, pose_split, t);
        else { char *fs = c ? valeur_str(c) : dup_(gs(V_FS)); k = decoupe(s, fs, NULL, pose_split, t); free(fs); }
        free(s);
        return nombre(k);
    }
    if (!strcmp(nom, "sub") || !strcmp(nom, "gsub")) return nombre(remplace(a, *nom == 'g'));
    if (!strcmp(nom, "match")) {
        char *s = valeur_str(a);
        regmatch_t m;
        int ok = !regexec(regex_de(b), s, 1, &m, 0);
        met(V_RSTART, nombre(ok ? m.rm_so + 1 : 0));
        met(V_RLENGTH, nombre(ok ? m.rm_eo - m.rm_so : -1));
        free(s);
        return nombre(ok ? m.rm_so + 1 : 0);
    }
    if (!strcmp(nom, "sprintf")) {
        char *f = valeur_str(a);
        Texte r = { 0 };
        ajoute(&r, "", 0);
        formate(&r, f, b);
        free(f);
        return texte_pris(r.p);
    }
    if (!strcmp(nom, "toupper") || !strcmp(nom, "tolower")) {
        char *s = valeur_str(a);
        for (char *p = s; *p; p++) *p = nom[2] == 'u' ? toupper((unsigned char)*p) : tolower((unsigned char)*p);
        return texte_pris(s);
    }
    if (!strcmp(nom, "int")) return nombre(trunc(valeur_num(a)));
    if (!strcmp(nom, "atan2")) { double y = valeur_num(a); return nombre(atan2(y, valeur_num(b))); }
    if (!strcmp(nom, "cos")) return nombre(cos(valeur_num(a)));
    if (!strcmp(nom, "sin")) return nombre(sin(valeur_num(a)));
    if (!strcmp(nom, "exp")) return nombre(exp(valeur_num(a)));
    if (!strcmp(nom, "log")) return nombre(log(valeur_num(a)));
    if (!strcmp(nom, "sqrt")) return nombre(sqrt(valeur_num(a)));
    static double graine;
    if (!strcmp(nom, "rand")) return nombre(rand() / (RAND_MAX + 1.0));
    if (!strcmp(nom, "srand")) {
        double avant = graine;
        graine = a ? valeur_num(a) : (double)time(NULL);
        srand((unsigned)graine);
        return nombre(avant);
    }
    if (!strcmp(nom, "system")) {
        char *s = valeur_str(a);
        vide_tout();
        int r = system(s);
        free(s);
        return nombre(r == -1 ? -1 : WIFEXITED(r) ? WEXITSTATUS(r) : 256 + WTERMSIG(r));
    }
    if (!strcmp(nom, "close")) { char *s = valeur_str(a); int r = ferme(s); free(s); return nombre(r); }
    /* fflush */
    if (!a) { vide_tout(); return nombre(0); }
    char *s = valeur_str(a);
    int r = -1;
    if (!*s) { vide_tout(); r = 0; }
    else for (Flux *x = flux; x; x = x->s) if (!strcmp(x->nom, s)) r = fflush(x->f);
    free(s);
    return nombre(r);
}
static Val appelle(Noeud *n)
{
    Fonction *f = fonctions;
    while (f && strcmp(f->nom, n->s)) f = f->s;
    if (!f) meurs("fonction inconnue : %s", n->s);
    Var *nouv = neuf((f->np + 1) * sizeof *nouv);
    int i = 0;
    for (Noeud *a = n->a; a; a = a->suite, i++) {
        if (i >= f->np) meurs("trop d'arguments pour %s", f->nom);
        if (a->genre == N_VAR) {
            Var *x = var_de(a);
            if (x->scalaire) nouv[i].v = duplique(&x->v), nouv[i].scalaire = 1;
            else if (x->t) nouv[i].t = x->t;
            else nouv[i].origine = x;                   /* genre encore inconnu */
        } else { nouv[i].v = evalue(a); nouv[i].scalaire = 1; }
    }
    int prets = i;
    if (++profondeur > 400) meurs("%s", "recursion trop profonde");
    Var *garde = loc;
    loc = nouv;
    libere(&retour);
    execute(f->corps);
    loc = garde;
    profondeur--;
    Val r = retour;
    retour = (Val){ 0 };
    for (i = 0; i < f->np; i++) {
        /* un tableau cree pour une variable encore indefinie de l'appelant lui reste acquis */
        int partage = i < prets && (nouv[i].origine || (nouv[i].t && !nouv[i].scalaire));
        if (!partage && nouv[i].t) { vide(nouv[i].t); free(nouv[i].t); }
        libere(&nouv[i].v);
    }
    free(nouv);
    return r;
}
static Val evalue(Noeud *n)
{
    switch (n->genre) {
    case N_NOMBRE: return nombre(n->n);
    case N_CHAINE: return texte(n->s);
    case N_REGEX: return nombre(vrai(n));
    case N_VAR:
        if (!n->local && n->var == V_NF) { fais_champs(); return nombre(nf); }
        return duplique(scalaire(var_de(n)));
    case N_ELEM: { Place p = place(n); return duplique(p.v); }
    case N_CHAMP: return champ((int)valeur_num(n->a));
    case N_AFF: {
        Val v;
        Place p;
        if (n->op == '=') {
            v = evalue(n->b);
            p = place(n->a);
        } else {
            double b = valeur_num(n->b);
            p = place(n->a);
            Val a = prends(p, n->a);
            v = nombre(calcule(n->op, num(&a), b));
            libere(&a);
        }
        Val r = duplique(&v);
        if (n->op == '=') { libere(&r); r = v; if (r.s) r.s = dup_(r.s); }
        range(p, n->a, v);
        return r;
    }
    case N_PREINC: case N_POSTINC: {
        Place p = place(n->a);
        Val a = prends(p, n->a);
        double x = num(&a), y = x + n->op;
        libere(&a);
        range(p, n->a, nombre(y));
        return nombre(n->genre == N_PREINC ? y : x);
    }
    case N_NEG: return nombre(-valeur_num(n->a));
    case N_PLUS: return n->op == 'p' ? evalue(n->a) : nombre(valeur_num(n->a));
    case N_NON: return nombre(!vrai(n->a));
    case N_BIN: { double a = valeur_num(n->a); return nombre(calcule(n->op, a, valeur_num(n->b))); }
    case N_CMP: return nombre(compare(n->a, n->b, n->op));
    case N_ET: return nombre(vrai(n->a) && vrai(n->b));
    case N_OU: return nombre(vrai(n->a) || vrai(n->b));
    case N_COND: return evalue(vrai(n->a) ? n->b : n->c);
    case N_CAT: {
        char *a = valeur_str(n->a), *b = valeur_str(n->b);
        size_t la = strlen(a), lb = strlen(b);
        a = mem(a, la + lb + 1);
        memcpy(a + la, b, lb + 1);
        free(b);
        return texte_pris(a);
    }
    case N_MATCH: {
        char *s = valeur_str(n->a);
        int r = !regexec(regex_de(n->b), s, 0, NULL, 0);
        free(s);
        return nombre(r != n->op);
    }
    case N_DANS: {
        char *k = indice(n->a);
        int r = element(tableau_de(var_de(n)), k, 0) != NULL;
        free(k);
        return nombre(r);
    }
    case N_APPEL: return appelle(n);
    case N_INTERNE: return interne(n);
    case N_GETLINE: {
        Texte t = { 0 };
        FILE *f = NULL;
        int r;
        if (n->op) {
            char *nom = valeur_str(n->b);
            f = ouvre(nom, n->op == '<' ? '<' : 'p');
            free(nom);
            if (!f) return nombre(-1);
            r = lit_record(f, &t);
        } else r = lit_principal(&t);
        if (r > 0) {
            if (n->a) { Place p = place(n->a); range(p, n->a, lu(t.p, t.n)); }
            else nouveau_record(lu(t.p, t.n));
            if (n->op == '|') met(V_NR, nombre(num(&glob[V_NR].v) + 1));
        }
        free(t.p);
        return nombre(r);
    }
    default: meurs("%s", "expression non prevue");
    }
    return nombre(0);
}
static int execute(Noeud *n)
{
    if (!n) return X_NORMAL;
    ligne_prog = n->ligne;
    int r;
    switch (n->genre) {
    case S_BLOC: for (Noeud *x = n->a; x; x = x->suite) if ((r = execute(x))) return r; return X_NORMAL;
    case S_EXPR: { Val v = evalue(n->a); libere(&v); return X_NORMAL; }
    case S_PRINT: case S_PRINTF: {
        Texte t = { 0 };
        ajoute(&t, "", 0);
        if (n->genre == S_PRINTF) {
            if (!n->a) meurs("%s", "printf sans format");
            char *f = valeur_str(n->a);
            formate(&t, f, n->a->suite);
            free(f);
        } else {
            if (!n->a) { refais_record(); chaine(&t, str(&rec0)); }
            for (Noeud *x = n->a; x; x = x->suite) {
                Val v = evalue(x);
                if (x != n->a) chaine(&t, gs(V_OFS));
                if (v.genre == V_NOMBRE) {
                    char *s = forme_nombre(v.n, gs(V_OFMT));
                    chaine(&t, s);
                    free(s);
                } else chaine(&t, str(&v));
                libere(&v);
            }
            chaine(&t, gs(V_ORS));
        }
        FILE *f = stdout;
        if (n->op) {
            char *nom = valeur_str(n->b);
            f = ouvre(nom, n->op);
            if (!f) meurs("impossible d'ouvrir %s", nom);
            free(nom);
        }
        fwrite(t.p, 1, t.n, f);
        free(t.p);
        return X_NORMAL;
    }
    case S_SI: return execute(vrai(n->a) ? n->b : n->c);
    case S_TANTQUE:
        while (vrai(n->a)) { r = execute(n->b); if (r == X_BREAK) break; if (r && r != X_CONTINUE) return r; }
        return X_NORMAL;
    case S_FAIRE:
        do { r = execute(n->b); if (r == X_BREAK) break; if (r && r != X_CONTINUE) return r; } while (vrai(n->a));
        return X_NORMAL;
    case S_POUR:
        execute(n->a);
        while (!n->c || vrai(n->c)) { r = execute(n->b); if (r == X_BREAK) break; if (r && r != X_CONTINUE) return r; execute(n->d); }
        return X_NORMAL;
    case S_POURDANS: {
        Noeud *dans = n->a;
        Tableau *t = tableau_de(var_de(dans));
        int k = 0, total = t->n;
        char **cles = mem(NULL, total * sizeof *cles);
        for (int i = 0; i < t->cap; i++) for (Elem *e = t->t[i]; e; e = e->s) cles[k++] = dup_(e->cle);
        r = X_NORMAL;
        for (int i = 0; i < total; i++) {
            Place p = place(dans->a);
            range(p, dans->a, lu(cles[i], strlen(cles[i])));
            r = execute(n->b);
            if (r == X_CONTINUE) r = X_NORMAL;
            if (r) break;
        }
        for (int i = 0; i < total; i++) free(cles[i]);
        free(cles);
        return r == X_BREAK ? X_NORMAL : r;
    }
    case S_DELETE: {
        Tableau *t = tableau_de(var_de(n));
        if (!n->a) vide(t);
        else { char *k = indice(n->a); supprime(t, k); free(k); }
        return X_NORMAL;
    }
    case S_NEXT: longjmp(vers_exit, X_NEXT);
    case S_NEXTFILE: longjmp(vers_exit, X_NEXTFILE);
    case S_EXIT: if (n->a) code_sortie = (int)valeur_num(n->a); longjmp(vers_exit, X_EXIT);
    case S_BREAK: return X_BREAK;
    case S_CONTINUE: return X_CONTINUE;
    case S_RETURN: if (n->a) { Val v = evalue(n->a); libere(&retour); retour = v; } return X_RETURN;
    default: meurs("%s", "instruction non prevue");
    }
    return X_NORMAL;
}

/* "nom=valeur" en operande */
static int affectation_ligne(const char *s)
{
    const char *p = s;
    if (!isalpha((unsigned char)*p) && *p != '_') return 0;
    while (isalnum((unsigned char)*p) || *p == '_') p++;
    if (*p != '=') return 0;
    char *nom = copie(s, p - s);
    int i = globale(nom);
    free(nom);
    if (i >= limite_globales) return 1;         /* variable que le programme ne nomme pas */
    Texte t = { 0 };
    ajoute(&t, "", 0);
    for (p++; *p; ) if (*p == '\\') { p++; echappe(&t, &p); } else car(&t, *p++);
    Val *v = scalaire(&glob[i]);
    libere(v);
    *v = lu(t.p, t.n);
    free(t.p);
    return 1;
}
static void usage(void) { fputs("usage: awk [-F sep] [-v var=valeur] ... {-f fichier ... | 'programme'} [argument ...]\n", stderr); exit(2); }
extern char **environ;
int main(int ac, char **av)
{
    static const char *speciales[] = { "FS", "RS", "OFS", "ORS", "OFMT", "CONVFMT", "SUBSEP", "NR", "NF", "FNR", "FILENAME", "ARGC", "ARGV", "ENVIRON", "RSTART", "RLENGTH" };
    int *ind[] = { &V_FS, &V_RS, &V_OFS, &V_ORS, &V_OFMT, &V_CONVFMT, &V_SUBSEP, &V_NR, &V_NF, &V_FNR, &V_FILENAME, &V_ARGC, &V_ARGV, &V_ENVIRON, &V_RSTART, &V_RLENGTH };
    for (int i = 0; i < 16; i++) *ind[i] = globale(speciales[i]);
    Texte prog = { 0 };
    char *fs = NULL, *defs[64];
    int ndefs = 0, i = 1, lu_f = 0;
    ajoute(&prog, "", 0);
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        char o = av[i][1];
        char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : NULL;
        if (!v) usage();
        if (o == 'F') fs = v;
        else if (o == 'v') { if (ndefs >= 64 || !strchr(v, '=')) usage(); defs[ndefs++] = v; }
        else if (o == 'f') {
            FILE *f = strcmp(v, "-") ? fopen(v, "r") : stdin;
            if (!f) meurs("impossible d'ouvrir %s", v);
            int c;
            while ((c = getc(f)) != EOF) car(&prog, c);
            car(&prog, '\n');
            if (f != stdin) fclose(f);
            lu_f = 1; fichier_prog = v;
        } else usage();
    }
    if (!lu_f) { if (i >= ac) usage(); chaine(&prog, av[i++]); }
    src = prog.p;
    programme();
    for (int k = 0; k < ndefs; k++) { char *e = strchr(defs[k], '='); char *n = copie(defs[k], e - defs[k]); globale(n); free(n); }
    for (int k = i; k < ac; k++) { char *e = strchr(av[k], '='); if (e && e > av[k]) { char *n = copie(av[k], e - av[k]); globale(n); free(n); } }
    glob = neuf((nglob + 1) * sizeof *glob);
    ligne_prog = 0;
    met(V_FS, texte(" ")); met(V_RS, texte("\n")); met(V_OFS, texte(" ")); met(V_ORS, texte("\n"));
    met(V_OFMT, texte("%.6g")); met(V_CONVFMT, texte("%.6g")); met(V_SUBSEP, texte("\034"));
    met(V_NR, nombre(0)); met(V_FNR, nombre(0)); met(V_FILENAME, texte("")); met(V_RSTART, nombre(0)); met(V_RLENGTH, nombre(0));
    for (int k = 0; k < 16; k++) if (*ind[k] != V_ARGV && *ind[k] != V_ENVIRON) glob[*ind[k]].scalaire = 1;
    Tableau *args = tableau_de(&glob[V_ARGV]), *env = tableau_de(&glob[V_ENVIRON]);
    pose_split(args, 0, "awk", 3);
    int na = 1;
    for (; i < ac; i++) pose_split(args, na++, av[i], strlen(av[i]));
    met(V_ARGC, nombre(na));
    for (char **e = environ; *e; e++) {
        char *eg = strchr(*e, '=');
        if (!eg) continue;
        char *k = copie(*e, eg - *e);
        Elem *x = element(env, k, 1);
        libere(&x->v); x->v = lu(eg + 1, strlen(eg + 1));
        free(k);
    }
    /* toutes les globales sont en place : les affectations sont possibles */
    limite_globales = nglob;
    if (fs) { Texte t = { 0 }; ajoute(&t, "", 0); const char *p = fs; while (*p) if (*p == '\\') { p++; echappe(&t, &p); } else car(&t, *p++);
        met(V_FS, texte(!strcmp(t.p, "t") ? "\t" : t.p)); free(t.p); }
    for (int k = 0; k < ndefs; k++) affectation_ligne(defs[k]);

    static int phase;                       /* 0 debut, 1 lecture, 2 fin */
    static Regle *r;
    static Texte t;
    int saut = setjmp(vers_exit);
    if (saut) {
        loc = NULL; profondeur = 0;
        if (saut == X_EXIT) { if (phase == 2) goto termine; phase = 2; goto fin; }
        if (saut == X_NEXTFILE) ferme_entree();
        goto lecture;
    }
    for (r = debut; r; r = r->s) execute(r->action);
    if (!regles && !fin_) goto termine;
    phase = 1;
lecture:
    if (phase != 1) goto fin;
    while (lit_principal(&t)) {
        nouveau_record(lu(t.p, t.n));
        for (r = regles; r; r = r->s) {
            int ok = !r->motif;
            if (r->fin) {
                if (!r->active && vrai(r->motif)) r->active = 1;
                if (r->active) { ok = 1; if (vrai(r->fin)) r->active = 0; }
            } else if (r->motif) ok = vrai(r->motif);
            if (!ok) continue;
            if (r->action) execute(r->action);
            else { refais_record(); fputs(str(&rec0), stdout); fputs(gs(V_ORS), stdout); }
        }
    }
fin:
    phase = 2;
    for (r = fin_; r; r = r->s) execute(r->action);
termine:
    for (Flux *x = flux; x; x = x->s) ferme_un(x);
    return fflush(stdout) ? 2 : code_sortie;
}
