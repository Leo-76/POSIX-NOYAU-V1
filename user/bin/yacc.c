/* yacc : analyseur LALR(1) en C a partir d'une grammaire */
#include <libc.h>
#include <posix.h>
#include <unistd.h>

static int ligne = 1;
static const char *fichier = "stdin";
static void meurs(const char *fmt, const char *a)
{
    fprintf(stderr, "yacc: %s:%d: ", fichier, ligne);
    fprintf(stderr, fmt, a);
    fputc('\n', stderr);
    exit(1);
}
static void *mem(void *p, size_t n) { if (!(p = realloc(p, n ? n : 1))) meurs("%s", "memoire insuffisante"); return p; }
static void *neuf(size_t n) { return memset(mem(NULL, n), 0, n); }
static char *copie(const char *s, size_t n) { char *d = mem(NULL, n + 1); memcpy(d, s, n); d[n] = 0; return d; }
typedef struct { char *p; size_t n, cap; } Texte;
static void ajoute(Texte *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) t->p = mem(t->p, t->cap = (t->n + n) * 2 + 64);
    memcpy(t->p + t->n, s, n); t->n += n; t->p[t->n] = 0;
}
static void chaine(Texte *t, const char *s) { ajoute(t, s, strlen(s)); }
static void car(Texte *t, int c) { char x = c; ajoute(t, &x, 1); }

/* ---------- symboles et regles ---------- */
enum { A_AUCUNE, A_GAUCHE, A_DROITE, A_NON };
typedef struct { char *nom; char *type; int terminal, numero, prio, assoc, defini; } Symbole;
static Symbole syms[600];
static int ns;
typedef struct { int gauche, n; int *droite; char *action; int prio, assoc, ligne; } Regle;
static Regle regles[1200];
static int nr;
static int symbole(const char *n, int terminal)
{
    for (int i = 0; i < ns; i++) if (!strcmp(syms[i].nom, n)) return i;
    if (ns >= 600) meurs("%s", "trop de symboles");
    syms[ns].nom = copie(n, strlen(n)); syms[ns].terminal = terminal; syms[ns].numero = -1;
    return ns++;
}

/* ---------- lecture ---------- */
static const char *p;
static Texte prologue, epilogue, union_;
static int depart = -1, attendus_sr = -1;
static int avance_car(void) { if (*p == '\n') ligne++; return *p ? (unsigned char)*p++ : 0; }
static void blancs(void)
{
    for (;;) {
        if (isspace((unsigned char)*p)) avance_car();
        else if (p[0] == '/' && p[1] == '*') { for (p += 2; *p && !(p[0] == '*' && p[1] == '/'); ) avance_car(); if (*p) p += 2; }
        else if (p[0] == '/' && p[1] == '/') while (*p && *p != '\n') p++;
        else return;
    }
}
/* copie une chaine, un caractere ou un commentaire du C ; 0 s'il n'y en a pas ici */
static int copie_c(Texte *t)
{
    if (*p == '"' || *p == '\'') {
        int g = avance_car();
        car(t, g);
        while (*p && *p != g) { if (*p == '\\' && p[1]) car(t, avance_car()); car(t, avance_car()); }
        if (*p) car(t, avance_car());
        return 1;
    }
    if (p[0] == '/' && p[1] == '*') {
        while (*p && !(p[0] == '*' && p[1] == '/')) car(t, avance_car());
        if (*p) { car(t, avance_car()); car(t, avance_car()); }
        return 1;
    }
    if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') car(t, avance_car()); return 1; }
    return 0;
}
static int echappe(void)
{
    int c = avance_car();
    if (c != '\\') return c;
    c = avance_car();
    switch (c) {
    case 'n': return '\n'; case 't': return '\t'; case 'r': return '\r'; case 'b': return '\b'; case 'f': return '\f'; case 'v': return '\v'; case 'a': return 7;
    case 'x': { int v = 0; while (isxdigit((unsigned char)*p)) v = v * 16 + (isdigit((unsigned char)*p) ? *p - '0' : (*p | 32) - 'a' + 10), p++; return v; }
    }
    if (c >= '0' && c <= '7') { int v = c - '0'; while (*p >= '0' && *p <= '7') v = v * 8 + *p++ - '0'; return v; }
    return c;
}
/* un nom ou un caractere litteral ; -1 si ce n'est ni l'un ni l'autre */
static int lit_symbole(void)
{
    blancs();
    if (*p == '\'') {
        const char *d = p++;
        int v = echappe();
        if (*p++ != '\'' || !v) meurs("%s", "caractere litteral incorrect");
        char *n = copie(d, p - d);
        int s = symbole(n, 1);
        syms[s].numero = v & 255;
        return s;
    }
    if (isalpha((unsigned char)*p) || *p == '_' || *p == '.') {
        const char *d = p;
        while (isalnum((unsigned char)*p) || *p == '_' || *p == '.') p++;
        return symbole(copie(d, p - d), 0);
    }
    return -1;
}
static char *lit_type(void)
{
    blancs();
    if (*p != '<') return NULL;
    const char *d = ++p;
    while (*p && *p != '>') p++;
    if (!*p) meurs("%s", "« > » manquant");
    return copie(d, p++ - d);
}
static void bloc_accolades(Texte *t)      /* de "{" a la "}" correspondante */
{
    int n = 0;
    do {
        if (!*p) meurs("%s", "« } » manquant");
        if (copie_c(t)) continue;
        if (*p == '{') n++;
        if (*p == '}') n--;
        car(t, avance_car());
    } while (n);
}
static void declarations(void)
{
    int prio = 0;
    for (;;) {
        blancs();
        if (!*p) meurs("%s", "« %% » manquant");
        if (p[0] == '%' && p[1] == '%') { p += 2; return; }
        if (p[0] == '%' && p[1] == '{') {
            for (p += 2; *p && !(p[0] == '%' && p[1] == '}'); ) if (!copie_c(&prologue)) car(&prologue, avance_car());
            if (!*p) meurs("%s", "« %%} » manquant");
            p += 2;
            car(&prologue, '\n');
            continue;
        }
        if (*p == ';') { p++; continue; }
        if (*p != '%') meurs("%s", "declaration attendue");
        p++;
        const char *d = p;
        while (isalpha((unsigned char)*p)) p++;
        char *mot = copie(d, p - d);
        if (!strcmp(mot, "union")) {
            blancs();
            if (*p != '{') meurs("%s", "« { » attendu apres %%union");
            union_.n = 0;
            bloc_accolades(&union_);
        } else if (!strcmp(mot, "start")) depart = lit_symbole();
        else if (!strcmp(mot, "expect")) { blancs(); attendus_sr = strtol(p, (char **)&p, 10); }
        else if (!strcmp(mot, "token") || !strcmp(mot, "type") || !strcmp(mot, "left") || !strcmp(mot, "right") || !strcmp(mot, "nonassoc")) {
            int assoc = *mot == 'l' ? A_GAUCHE : *mot == 'r' ? A_DROITE : *mot == 'n' ? A_NON : A_AUCUNE;
            int type = !strcmp(mot, "type");
            if (assoc) prio++;
            char *etiquette = lit_type();
            for (;;) {
                blancs();
                if (*p == ',') { p++; continue; }
                if (*p == '<') { etiquette = lit_type(); continue; }
                int s = lit_symbole();
                if (s < 0) break;
                if (!type) syms[s].terminal = 1;
                if (assoc) { syms[s].prio = prio; syms[s].assoc = assoc; }
                if (etiquette) syms[s].type = etiquette;
                blancs();
                if (isdigit((unsigned char)*p)) syms[s].numero = strtol(p, (char **)&p, 10);
            }
        } else meurs("declaration inconnue : %%%s", mot);
    }
}
/* traduit $$, $n et $<type>n ; "long" est le nombre de symboles qui precedent l'action */
static char *traduis(const char *a, int gauche, const int *droite, int longueur)
{
    Texte t = { 0 };
    ajoute(&t, "", 0);
    const char *garde = p;
    int lg = ligne;
    p = a;
    while (*p) {
        if (copie_c(&t)) continue;
        if (*p != '$') { car(&t, avance_car()); continue; }
        p++;
        char *type = NULL;
        if (*p == '<') type = lit_type();
        if (*p == '$') {
            p++;
            if (!type && gauche >= 0) type = syms[gauche].type;
            chaine(&t, "yyval");
        } else {
            char *f;
            long n = strtol(p, &f, 10);
            if (f == p) { car(&t, '$'); continue; }
            p = f;
            if (n > longueur) meurs("%s", "$n au dela des symboles de la regle");
            if (!type && n > 0) type = syms[droite[n - 1]].type;
            char x[48];
            snprintf(x, sizeof x, "yypile[%ld]", n - longueur);
            chaine(&t, x);
        }
        if (union_.n) {
            if (!type) meurs("%s", "$$ ou $n sans type alors que %union est employee");
            car(&t, '.'); chaine(&t, type);
        }
    }
    p = garde; ligne = lg;
    return t.p;
}
static int nanonymes;
static void grammaire(void)
{
    int gauche = -1;
    for (;;) {
        blancs();
        if (!*p) break;
        if (p[0] == '%' && p[1] == '%') { p += 2; chaine(&epilogue, p); break; }
        if (*p == ';') { p++; continue; }
        if (*p != '|') {
            gauche = lit_symbole();
            if (gauche < 0) meurs("%s", "regle attendue");
            if (syms[gauche].terminal) meurs("un jeton ne peut pas avoir de regle : %s", syms[gauche].nom);
            blancs();
            if (*p != ':') meurs("%s", "« : » attendu");
            p++;
        } else { if (gauche < 0) meurs("%s", "« | » inattendu"); p++; }
        if (depart < 0) depart = gauche;
        syms[gauche].defini = 1;
        int droite[64], n = 0, prio = 0, assoc = 0, lg = ligne;
        Texte action = { 0 };
        int a_action = 0;
        for (;;) {
            blancs();
            if (p[0] == '%' && !strncmp(p, "%prec", 5)) {
                p += 5;
                int s = lit_symbole();
                if (s < 0) meurs("%s", "jeton attendu apres %prec");
                prio = syms[s].prio; assoc = syms[s].assoc;
                continue;
            }
            const char *avant = p;
            int lavant = ligne;
            int suivant = -1;
            if (*p != '{') {
                suivant = lit_symbole();
                if (suivant < 0) break;
                blancs();
                if (*p == ':') { p = avant; ligne = lavant; break; }        /* debut de la regle suivante */
            }
            if (a_action) {
                /* une action au milieu devient une regle vide */
                if (n >= 63) meurs("%s", "regle trop longue");
                char nom[24];
                snprintf(nom, sizeof nom, "$$%d", ++nanonymes);
                int m = symbole(nom, 0);
                syms[m].defini = 1;
                if (nr >= 1200) meurs("%s", "trop de regles");
                regles[nr++] = (Regle){ m, 0, NULL, traduis(action.p, -1, droite, n), 0, 0, lg };
                droite[n++] = m;
                action.n = 0; a_action = 0;
            }
            if (suivant < 0) {
                if (*p != '{') break;
                bloc_accolades(&action);
                a_action = 1;
                continue;
            }
            if (n >= 63) meurs("%s", "regle trop longue");
            droite[n++] = suivant;
            if (syms[suivant].terminal && syms[suivant].prio) prio = syms[suivant].prio, assoc = syms[suivant].assoc;
        }
        if (nr >= 1200) meurs("%s", "trop de regles");
        Regle *r = &regles[nr++];
        *r = (Regle){ gauche, n, mem(NULL, n * sizeof(int)), NULL, prio, assoc, lg };
        memcpy(r->droite, droite, n * sizeof(int));
        if (a_action) r->action = traduis(action.p, gauche, droite, n);
        else if (union_.n == 0) r->action = NULL;
    }
}

/* ---------- LALR(1) ---------- */
#define MOTS 10                         /* 640 terminaux au plus */
typedef struct { unsigned long b[MOTS]; } Bits;
static int unit(Bits *a, const Bits *b) { int c = 0; for (int i = 0; i < MOTS; i++) { unsigned long v = a->b[i] | b->b[i]; c |= v != a->b[i]; a->b[i] = v; } return c; }
static void met(Bits *a, int i) { a->b[i / 64] |= 1UL << (i % 64); }
static int a_bit(const Bits *a, int i) { return a->b[i / 64] >> (i % 64) & 1; }
static Bits premiers[600];
static int annulable[600];
static void calcule_premiers(void)
{
    for (int i = 0; i < ns; i++) if (syms[i].terminal) met(&premiers[i], i);
    for (int change = 1; change; ) {
        change = 0;
        for (int i = 0; i < nr; i++) {
            Regle *r = &regles[i];
            int k = 0;
            for (; k < r->n; k++) {
                change |= unit(&premiers[r->gauche], &premiers[r->droite[k]]);
                if (!annulable[r->droite[k]]) break;
            }
            if (k == r->n && !annulable[r->gauche]) annulable[r->gauche] = change = 1;
        }
    }
}
typedef struct { int regle, point; Bits la; } Item;
typedef struct { Item *noyau; int n; int *vers; int a_faire; } Etat;
static Etat *etats;
static int ne, cape;
static Item *ferm;
static int nferm, capferm;
static int *place_item;                 /* place + 1 d'une regle au point 0 */
static void fermeture(const Etat *e)
{
    if (e->n > capferm) ferm = mem(ferm, (capferm = e->n + 256) * sizeof *ferm);
    memcpy(ferm, e->noyau, e->n * sizeof *ferm);
    nferm = e->n;
    memset(place_item, 0, nr * sizeof *place_item);
    for (int i = 0; i < nferm; i++) if (!ferm[i].point) place_item[ferm[i].regle] = i + 1;
    for (int change = 1; change; ) {
        change = 0;
        for (int i = 0; i < nferm; i++) {
            Regle *r = &regles[ferm[i].regle];
            if (ferm[i].point >= r->n) continue;
            int b = r->droite[ferm[i].point];
            if (syms[b].terminal) continue;
            Bits la = { { 0 } };
            int k = ferm[i].point + 1;
            for (; k < r->n; k++) { unit(&la, &premiers[r->droite[k]]); if (!annulable[r->droite[k]]) break; }
            if (k == r->n) unit(&la, &ferm[i].la);
            for (int q = 0; q < nr; q++) {
                if (regles[q].gauche != b) continue;
                int j = place_item[q] - 1;
                if (j < 0) {
                    if (nferm == capferm) ferm = mem(ferm, (capferm = capferm * 2 + 256) * sizeof *ferm);
                    ferm[nferm] = (Item){ q, 0, la };
                    place_item[q] = ++nferm;
                    change = 1;
                } else change |= unit(&ferm[j].la, &la);
            }
        }
    }
}
static int cmp_item(const void *a, const void *b)
{
    const Item *x = a, *y = b;
    return x->regle != y->regle ? x->regle - y->regle : x->point - y->point;
}
/* l'etat de meme noyau (aux terminaux attendus pres), complete au besoin */
static int etat_de(Item *noyau, int n)
{
    qsort(noyau, n, sizeof *noyau, cmp_item);
    for (int i = 0; i < ne; i++) {
        if (etats[i].n != n) continue;
        int k = 0;
        while (k < n && etats[i].noyau[k].regle == noyau[k].regle && etats[i].noyau[k].point == noyau[k].point) k++;
        if (k < n) continue;
        for (k = 0; k < n; k++) if (unit(&etats[i].noyau[k].la, &noyau[k].la)) etats[i].a_faire = 1;
        return i;
    }
    if (ne >= 4000) meurs("%s", "trop d'etats");
    if (ne == cape) etats = mem(etats, (cape = cape * 2 + 128) * sizeof *etats);
    etats[ne] = (Etat){ mem(NULL, n * sizeof *noyau), n, mem(NULL, ns * sizeof(int)), 1 };
    memcpy(etats[ne].noyau, noyau, n * sizeof *noyau);
    for (int s = 0; s < ns; s++) etats[ne].vers[s] = -1;
    return ne++;
}
static void construis(void)
{
    place_item = mem(NULL, nr * sizeof *place_item);
    Item d = { 0, 0, { { 0 } } };
    met(&d.la, 0);                      /* symbole 0 : fin du texte */
    etat_de(&d, 1);
    Item *suivants = NULL;
    int cap = 0;
    for (int encore = 1; encore; ) {
        encore = 0;
        for (int i = 0; i < ne; i++) {
            if (!etats[i].a_faire) continue;
            etats[i].a_faire = 0; encore = 1;
            fermeture(&etats[i]);
            if (nferm > cap) suivants = mem(suivants, (cap = nferm * 2) * sizeof *suivants);
            for (int s = 1; s < ns; s++) {
                int n = 0;
                for (int k = 0; k < nferm; k++) {
                    Regle *r = &regles[ferm[k].regle];
                    if (ferm[k].point < r->n && r->droite[ferm[k].point] == s) { suivants[n] = ferm[k]; suivants[n++].point++; }
                }
                if (n) { int v = etat_de(suivants, n); etats[i].vers[s] = v; }
            }
        }
    }
    free(suivants);
}

/* ---------- tables, conflits et sortie ---------- */
/* action : 0 erreur, n > 0 decalage vers n-1, n < 0 reduction par -n-1 (regle 0 : accepter) */
static int *actions, *defauts, *reductions_utiles;
static int conflits_sr, conflits_rr;
static int *terminaux, nterm, *nonterm, nnt;
static void tables(FILE *rapport)
{
    actions = neuf((size_t)ne * nterm * sizeof *actions);
    defauts = neuf(ne * sizeof *defauts);
    reductions_utiles = neuf(nr * sizeof *reductions_utiles);
    for (int e = 0; e < ne; e++) {
        int *a = actions + (size_t)e * nterm;
        fermeture(&etats[e]);
        if (rapport) {
            fprintf(rapport, "\netat %d\n", e);
            for (int k = 0; k < nferm; k++) {
                Regle *r = &regles[ferm[k].regle];
                if (k >= etats[e].n && ferm[k].point) continue;
                fprintf(rapport, "\t%s :", syms[r->gauche].nom);
                for (int j = 0; j <= r->n; j++) { if (j == ferm[k].point) fprintf(rapport, " ."); if (j < r->n) fprintf(rapport, " %s", syms[r->droite[j]].nom); }
                fprintf(rapport, "   (%d)\n", ferm[k].regle);
            }
        }
        char *interdit = neuf(nterm);
        for (int t = 0; t < nterm; t++) if (etats[e].vers[terminaux[t]] >= 0) a[t] = etats[e].vers[terminaux[t]] + 1;
        for (int k = 0; k < nferm; k++) {
            int q = ferm[k].regle;
            Regle *r = &regles[q];
            if (ferm[k].point < r->n) continue;
            for (int t = 0; t < nterm; t++) {
                int s = terminaux[t];
                if (!a_bit(&ferm[k].la, s) || interdit[t]) continue;
                if (!a[t]) a[t] = -q - 1;
                else if (a[t] > 0) {
                    if (r->prio && syms[s].prio) {
                        if (r->prio > syms[s].prio || (r->prio == syms[s].prio && syms[s].assoc == A_GAUCHE)) a[t] = -q - 1;
                        else if (r->prio == syms[s].prio && syms[s].assoc == A_NON) a[t] = 0, interdit[t] = 1;
                    } else {
                        conflits_sr++;
                        if (rapport) fprintf(rapport, "  conflit decalage/reduction sur %s : decalage, plutot que la regle %d\n", syms[s].nom, q);
                    }
                } else if (-a[t] - 1 != q) {
                    conflits_rr++;
                    int autre = -a[t] - 1;
                    if (q < autre) a[t] = -q - 1;
                    if (rapport) fprintf(rapport, "  conflit reduction/reduction sur %s : regle %d\n", syms[s].nom, q < autre ? q : autre);
                }
            }
        }
        free(interdit);
        /* la reduction la plus frequente devient le choix par defaut, sauf si "error" est attendu */
        int meilleur = 0, nb = 0, erreur = -1;
        for (int t = 0; t < nterm; t++) if (!strcmp(syms[terminaux[t]].nom, "error")) erreur = t;
        if (erreur < 0 || !a[erreur])
            for (int t = 0; t < nterm; t++) {
                if (a[t] >= 0 || a[t] == -1) continue;
                int c = 0;
                for (int u = 0; u < nterm; u++) c += a[u] == a[t];
                if (c > nb) nb = c, meilleur = a[t];
            }
        defauts[e] = meilleur;
        for (int t = 0; t < nterm; t++) {
            if (a[t] < 0) reductions_utiles[-a[t] - 1] = 1;
            if (rapport && a[t] && a[t] != meilleur) {
                if (a[t] > 0) fprintf(rapport, "\t%s\tdecaler %d\n", syms[terminaux[t]].nom, a[t] - 1);
                else if (a[t] == -1) fprintf(rapport, "\t%s\taccepter\n", syms[terminaux[t]].nom);
                else fprintf(rapport, "\t%s\treduire %d\n", syms[terminaux[t]].nom, -a[t] - 1);
            }
        }
        if (rapport && meilleur) fprintf(rapport, "\t.\treduire %d\n", -meilleur - 1);
        if (rapport) for (int j = 0; j < nnt; j++) if (etats[e].vers[nonterm[j]] >= 0) fprintf(rapport, "\t%s\taller %d\n", syms[nonterm[j]].nom, etats[e].vers[nonterm[j]]);
    }
}
static void table(FILE *o, const char *nom, const int *v, int n)
{
    fprintf(o, "static const short %s[%d] = {", nom, n);
    for (int i = 0; i < n; i++) fprintf(o, "%s%d,", i % 16 ? "" : "\n\t", v[i]);
    fprintf(o, "\n};\n");
}
static void definitions_jetons(FILE *o)
{
    for (int i = 0; i < ns; i++) {
        const char *n = syms[i].nom;
        if (!syms[i].terminal || *n == '\'' || !strcmp(n, "error") || !strcmp(n, "$end") || strchr(n, '.')) continue;
        fprintf(o, "#define %s %d\n", n, syms[i].numero);
    }
    if (union_.n) fprintf(o, "#ifndef YYSTYPE_DECLARE\n#define YYSTYPE_DECLARE\ntypedef union %s YYSTYPE;\n#endif\n", union_.p);
    else fprintf(o, "#ifndef YYSTYPE\n#define YYSTYPE int\n#endif\n");
    fprintf(o, "extern YYSTYPE yylval;\n");
}
static const char *moteur =
"#ifndef YYMAXDEPTH\n#define YYMAXDEPTH 10000\n#endif\n"
"#define yyerrok (yyerrflag = 0)\n#define yyclearin (yychar = -1)\n#define YYACCEPT goto yyaccepte\n#define YYABORT goto yyabandon\n"
"#define YYERROR goto yyerreur\n#define YYRECOVERING() (yyerrflag != 0)\n"
"YYSTYPE yylval;\nint yychar, yynerrs, yyerrflag;\n#if YYDEBUG\nint yydebug;\n#endif\n"
"static int yytraduit(int c)\n{\n\tif (c <= 0) return 0;\n\tif (c > YYMAXJETON) return YYINCONNU;\n\treturn yytrad[c];\n}\n"
"int yyparse(void)\n{\n"
"\tstatic short yyetats[YYMAXDEPTH];\n\tstatic YYSTYPE yyvaleurs[YYMAXDEPTH];\n"
"\tint yyn, yyt, yyetat = 0, yysommet = 0, yyregle, yylongueur;\n\tYYSTYPE yyval, *yypile;\n"
"\tmemset(&yyval, 0, sizeof yyval);\n\tyychar = -1;\n\tyynerrs = 0;\n\tyyerrflag = 0;\n\tyyetats[0] = 0;\n"
"\tfor (;;) {\n\t\tif (yychar < 0) {\n\t\t\tyychar = yylex();\n\t\t\tif (yychar < 0) yychar = 0;\n\t\t}\n"
"\t\tyyt = yytraduit(yychar);\n\t\tyyn = yyaction[yyetat * YYNTERM + yyt];\n\t\tif (!yyn) yyn = yydefaut[yyetat];\n"
"#if YYDEBUG\n\t\tif (yydebug) fprintf(stderr, \"etat %d, jeton %d, action %d\\n\", yyetat, yychar, yyn);\n#endif\n"
"\t\tif (yyn > 0) {\n\t\t\tif (yysommet + 1 >= YYMAXDEPTH) goto yydeborde;\n"
"\t\t\tyyetat = yyn - 1;\n\t\t\tyyetats[++yysommet] = yyetat;\n\t\t\tyyvaleurs[yysommet] = yylval;\n\t\t\tyychar = -1;\n\t\t\tif (yyerrflag) yyerrflag--;\n\t\t\tcontinue;\n\t\t}\n"
"\t\tif (!yyn) goto yyfaute;\n\t\tyyregle = -yyn - 1;\n\t\tif (!yyregle) goto yyaccepte;\n"
"\t\tyylongueur = yylong[yyregle];\n\t\tyypile = yyvaleurs + yysommet;\n\t\tif (yylongueur) yyval = yypile[1 - yylongueur];\n"
"\t\tswitch (yyregle) {\n";
static const char *fin_moteur =
"\t\t}\n\t\tif (yysommet - yylongueur + 1 >= YYMAXDEPTH) goto yydeborde;\n\t\tyysommet -= yylongueur;\n"
"\t\tyyetat = yyaller[yyetats[yysommet] * YYNNT + yygauche[yyregle]];\n\t\tyyetats[++yysommet] = yyetat;\n\t\tyyvaleurs[yysommet] = yyval;\n\t\tcontinue;\n"
"\tyyfaute:\n\t\tif (!yyerrflag) {\n\t\t\tyyerror(\"syntax error\");\n\t\t\tyynerrs++;\n\t\t}\n"
"\tyyrattrape:\n\t\tif (yyerrflag == 3) {\n\t\t\t/* le jeton en cause est jete */\n\t\t\tif (!yychar) goto yyabandon;\n\t\t\tyychar = -1;\n\t\t\tcontinue;\n\t\t}\n"
"\t\tyyerrflag = 3;\n\t\tfor (;;) {\n\t\t\tyyn = YYERREUR < 0 ? 0 : yyaction[yyetats[yysommet] * YYNTERM + YYERREUR];\n\t\t\tif (yyn > 0) break;\n\t\t\tif (!yysommet) goto yyabandon;\n\t\t\tyysommet--;\n\t\t}\n"
"\t\tif (yysommet + 1 >= YYMAXDEPTH) goto yydeborde;\n\t\tyyetat = yyn - 1;\n\t\tyyetats[++yysommet] = yyetat;\n\t\tyyvaleurs[yysommet] = yylval;\n\t\tcontinue;\n"
"\tyyerreur:\n\t\tyysommet -= yylongueur;\n\t\tyyetat = yyetats[yysommet];\n\t\tyynerrs++;\n\t\tgoto yyrattrape;\n"
"\t}\nyydeborde:\n\tyyerror(\"yacc stack overflow\");\n\treturn 2;\nyyaccepte:\n\treturn 0;\nyyabandon:\n\treturn 1;\n}\n";
int main(int ac, char **av)
{
    const char *prefixe = "y", *p_sym = NULL;
    int c, entete = 0, verbeux = 0, sans_lignes = 0, debogage = 0;
    while ((c = getopt(ac, av, "b:dlp:tv")) != -1) switch (c) {
        case 'b': prefixe = optarg; break;
        case 'd': entete = 1; break;
        case 'l': sans_lignes = 1; break;
        case 'p': p_sym = optarg; break;
        case 't': debogage = 1; break;
        case 'v': verbeux = 1; break;
        default: goto usage;
    }
    if (ac - optind != 1) {
    usage:
        fputs("usage: yacc [-dltv] [-b prefixe] [-p prefixe] grammaire\n", stderr);
        return 2;
    }
    (void)sans_lignes;                  /* aucune directive #line n'est ecrite */
    fichier = av[optind];
    FILE *f = strcmp(fichier, "-") ? fopen(fichier, "r") : stdin;
    if (!f) meurs("%s", "impossible d'ouvrir la grammaire");
    Texte tout = { 0 };
    ajoute(&tout, "", 0);
    int x;
    while ((x = getc(f)) != EOF) car(&tout, x);
    p = tout.p;
    symbole("$end", 1); syms[0].numero = 0;
    int erreur = symbole("error", 1);
    syms[erreur].numero = 256;
    int accept = symbole("$accept", 0);
    syms[accept].defini = 1;
    nr = 1;                             /* regle 0 : $accept -> depart */
    declarations();
    grammaire();
    if (nr == 1) meurs("%s", "aucune regle");
    if (syms[depart].terminal) meurs("%s", "symbole de depart incorrect");
    static int d0;
    d0 = depart;
    regles[0] = (Regle){ accept, 1, &d0, NULL, 0, 0, 0 };
    for (int i = 0; i < ns; i++) if (!syms[i].terminal && !syms[i].defini) meurs("symbole sans regle ni declaration de jeton : %s", syms[i].nom);
    /* numeros des jetons nommes */
    int libre = 257, max = 256;
    for (int i = 0; i < ns; i++) if (syms[i].terminal) {
        if (syms[i].numero < 0) {
            for (int pris = 1; pris; ) { pris = 0; for (int k = 0; k < ns; k++) if (syms[k].terminal && syms[k].numero == libre) pris = 1, libre++; }
            syms[i].numero = libre++;
        }
        if (syms[i].numero > max) max = syms[i].numero;
    }
    terminaux = mem(NULL, ns * sizeof *terminaux); nonterm = mem(NULL, ns * sizeof *nonterm);
    for (int i = 0; i < ns; i++) if (syms[i].terminal) terminaux[nterm++] = i; else nonterm[nnt++] = i;
    calcule_premiers();
    construis();
    char nom[1024];
    FILE *rapport = NULL;
    if (verbeux) {
        snprintf(nom, sizeof nom, "%s.output", prefixe);
        if (!(rapport = fopen(nom, "w"))) meurs("impossible d'ecrire %s", nom);
    }
    tables(rapport);
    int inutiles = 0;
    for (int i = 1; i < nr; i++) inutiles += !reductions_utiles[i];
    if (rapport) {
        fprintf(rapport, "\n%d terminaux, %d non terminaux, %d regles, %d etats\n", nterm, nnt, nr, ne);
        fclose(rapport);
    }
    if (conflits_sr && conflits_sr != attendus_sr) fprintf(stderr, "yacc: %d conflit(s) decalage/reduction\n", conflits_sr);
    if (conflits_rr) fprintf(stderr, "yacc: %d conflit(s) reduction/reduction\n", conflits_rr);
    if (inutiles) fprintf(stderr, "yacc: %d regle(s) jamais reduite(s)\n", inutiles);

    static const char *externes[] = { "parse", "lex", "error", "lval", "char", "nerrs", "debug" };
    snprintf(nom, sizeof nom, "%s.tab.c", prefixe);
    FILE *o = fopen(nom, "w");
    if (!o) meurs("impossible d'ecrire %s", nom);
    fputs("#include <stdio.h>\n#include <string.h>\n", o);
    if (p_sym) for (int i = 0; i < 7; i++) fprintf(o, "#define yy%s %s%s\n", externes[i], p_sym, externes[i]);
    fprintf(o, "#ifndef YYDEBUG\n#define YYDEBUG %d\n#endif\n", debogage);
    definitions_jetons(o);
    fputs(prologue.p ? prologue.p : "", o);
    fputs("int yylex(void);\nint yyparse(void);\n", o);
    int *trad = neuf((max + 1) * sizeof *trad), inconnu = 1;
    for (int i = 0; i <= max; i++) trad[i] = -1;
    for (int t = 0; t < nterm; t++) trad[syms[terminaux[t]].numero] = t;
    /* la colonne "inconnu" est celle de error, qui n'est jamais rendue par yylex */
    for (int t = 0; t < nterm; t++) if (terminaux[t] == erreur) inconnu = t;
    for (int i = 0; i <= max; i++) if (trad[i] < 0) trad[i] = nterm;
    int large = nterm + 1;
    (void)inconnu;
    fprintf(o, "#define YYNTERM %d\n#define YYNNT %d\n#define YYMAXJETON %d\n#define YYINCONNU %d\n", large, nnt, max, nterm);
    int utilise_erreur = 0;
    for (int i = 1; i < nr; i++) for (int k = 0; k < regles[i].n; k++) if (regles[i].droite[k] == erreur) utilise_erreur = 1;
    for (int t = 0; t < nterm; t++) if (terminaux[t] == erreur) fprintf(o, "#define YYERREUR %d\n", utilise_erreur ? t : -1);
    table(o, "yytrad", trad, max + 1);
    int *v = neuf((size_t)ne * large * sizeof *v);
    for (int e = 0; e < ne; e++) for (int t = 0; t < nterm; t++) v[e * large + t] = actions[e * nterm + t];
    table(o, "yyaction", v, ne * large);
    table(o, "yydefaut", defauts, ne);
    int *aller = neuf((size_t)ne * nnt * sizeof *aller);
    for (int e = 0; e < ne; e++) for (int j = 0; j < nnt; j++) aller[e * nnt + j] = etats[e].vers[nonterm[j]] < 0 ? 0 : etats[e].vers[nonterm[j]];
    table(o, "yyaller", aller, ne * nnt);
    int *lg = neuf(nr * sizeof *lg), *g = neuf(nr * sizeof *g);
    for (int i = 0; i < nr; i++) { lg[i] = regles[i].n; for (int j = 0; j < nnt; j++) if (nonterm[j] == regles[i].gauche) g[i] = j; }
    table(o, "yylong", lg, nr);
    table(o, "yygauche", g, nr);
    fputs(moteur, o);
    for (int i = 1; i < nr; i++) if (regles[i].action) fprintf(o, "\t\tcase %d:\n%s\n\t\t\tbreak;\n", i, regles[i].action);
    fputs("\t\tdefault:\n\t\t\tbreak;\n", o);
    fputs(fin_moteur, o);
    fputs(epilogue.p ? epilogue.p : "", o);
    if (fclose(o)) meurs("erreur d'ecriture : %s", nom);
    if (entete) {
        snprintf(nom, sizeof nom, "%s.tab.h", prefixe);
        if (!(o = fopen(nom, "w"))) meurs("impossible d'ecrire %s", nom);
        if (p_sym) fprintf(o, "#define yylval %slval\n", p_sym);
        definitions_jetons(o);
        if (fclose(o)) meurs("erreur d'ecriture : %s", nom);
    }
    return 0;
}
