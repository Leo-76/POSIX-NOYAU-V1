/* psh : shell POSIX portable (Linux, macOS), inspire du Bourne shell.
 *   commandes, pipelines, && || ; &, ! ; redirections < > >> 2> 2>&1 n>&m ;
 *   variables, export, $VAR ${VAR:-x} ${#VAR} $? $$ $# $@ $* $1.., $(cmd) `cmd` $((arith)),
 *   guillemets, jokers (glob), ~ ;
 *   documents en ligne << et <<- ; case/esac, if/elif/else/fi, for/in/do/done, while/until, ( sous-shell ), { groupe }, fonctions, break, continue, return ;
 *   builtins : cd pwd exit export unset set shift read echo test [ true false : . source eval wait type history ;
 *   interactif : edition de ligne (fleches, Ctrl-A/E/U/K/L), historique (fleches haut/bas, fichier ~/.psh_history, !! et !n)
 *   confort : complement avec Tab, Ctrl-W, invite PS1 avec \u \h \w \$, accents (UTF-8) ;
 *   mode V7 (psh --v7, set -o v7, ou PSH_V7=1) : # efface un caractere, @ efface la ligne, \# et \@ les tapent ;
 *   modes : psh, psh [--v7] script [args], psh -c 'commande'. */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <glob.h>
#include <fnmatch.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <dirent.h>

extern char **environ;

/* ---------------- variables ---------------- */
struct var { char *nom, *val; int exporte; struct var *suiv; };
static struct var *vars;
#define HIST_MAX 1000
static char *hist[HIST_MAX]; static int hist_n;
static char *get_var(const char *n) { for (struct var *v = vars; v; v = v->suiv) if (!strcmp(v->nom, n)) return v->val; return NULL; }
static void set_var(const char *n, const char *val)
{
    for (struct var *v = vars; v; v = v->suiv) if (!strcmp(v->nom, n)) { free(v->val); v->val = strdup(val); return; }
    struct var *v = calloc(1, sizeof *v); v->nom = strdup(n); v->val = strdup(val); v->suiv = vars; vars = v;
}
static void exporte_var(const char *n) { for (struct var *v = vars; v; v = v->suiv) if (!strcmp(v->nom, n)) { v->exporte = 1; return; } set_var(n, ""); vars->exporte = 1; }
static void unset_var(const char *n)
{
    for (struct var **p = &vars; *p; p = &(*p)->suiv) if (!strcmp((*p)->nom, n)) { struct var *v = *p; *p = v->suiv; free(v->nom); free(v->val); free(v); return; }
}
static char **fabrique_env(void)
{
    int n = 0; for (struct var *v = vars; v; v = v->suiv) if (v->exporte) n++;
    char **e = calloc((size_t)n + 1, sizeof *e); int i = 0;
    for (struct var *v = vars; v; v = v->suiv) if (v->exporte) { size_t l = strlen(v->nom) + strlen(v->val) + 2; e[i] = malloc(l); snprintf(e[i++], l, "%s=%s", v->nom, v->val); }
    return e;
}

/* ---------------- etat du shell ---------------- */
static int statut, interactif, nom_est_script, dernier_bg;
static char *nom_shell = "psh";
static char **pos_args; static int pos_n;           /* $1.. */
static int boucle_stop, boucle_cont, retour_flag;   /* break, continue, return */
static int mode_v7;
static pid_t pid_shell; static int en_enfant;   /* vrai dans un processus fils : exit doit utiliser _exit (ne pas toucher a l'entree partagee) */

/* ---------------- noeuds ---------------- */
enum { N_SIMPLE, N_PIPE, N_AND, N_OR, N_SEQ, N_BG, N_NOT, N_IF, N_FOR, N_WHILE, N_SUB, N_FUNC, N_CASE };
struct redir { int fd; int type; char *cible; int litteral; struct redir *suiv; };   /* type : 0 <, 1 >, 2 >>, 3 dup >&n, 4 <&n, 5 << (cible = le texte) */
struct node {
    int type; struct node *a, *b, *c; char **mots; int nmots; char *nom; int until;
    struct node **cmds; int ncmds; struct redir *redirs; char **assign; int nassign;
};
static struct node *nouveau(int t) { struct node *n = calloc(1, sizeof *n); n->type = t; return n; }

/* ---------------- lexeur ---------------- */
enum { T_FIN, T_MOT, T_NL, T_PIPE, T_OR, T_AND, T_BG, T_SEMI, T_DSEMI, T_LP, T_RP, T_LT, T_GT, T_APP, T_DUPO, T_DUPI, T_HERE, T_ERR };
struct tok { int type; char *mot; int fd; int litteral; };
static struct tok *toks; static int ntok, ptok; static int incomplet;

static void ajoute(int t, char *m, int fd)
{
    toks = realloc(toks, sizeof *toks * (size_t)(ntok + 1));
    toks[ntok].type = t; toks[ntok].mot = m; toks[ntok].fd = fd; toks[ntok].litteral = 0; ntok++;
}
/* documents en ligne en attente : leur texte commence a la fin de la ligne courante */
struct attente { int tok; char *delim; int tabs; };
#define ATTENTE_MAX 16
static int ouvre_here(const char *s, size_t *pi, int fd, struct attente *at, int *nat)
{
    size_t i = *pi; int tabs = 0, litteral = 0;
    if (s[i] == '-') { tabs = 1; i++; }
    while (s[i] == ' ' || s[i] == '\t') i++;
    char *d = malloc(strlen(s + i) + 1); size_t l = 0;
    while (s[i] && !strchr(" \t\n|&;()<>", s[i])) {
        if (s[i] == '\\' && s[i + 1]) { litteral = 1; d[l++] = s[i + 1]; i += 2; }
        else if (s[i] == '\'' || s[i] == '"') { char g = s[i++]; litteral = 1; while (s[i] && s[i] != g) d[l++] = s[i++]; if (s[i]) i++; }
        else d[l++] = s[i++];
    }
    d[l] = 0; *pi = i;
    if ((!l && !litteral) || *nat >= ATTENTE_MAX) { free(d); ajoute(T_ERR, NULL, fd); return 0; }
    ajoute(T_HERE, NULL, fd); toks[ntok - 1].litteral = litteral;
    at[*nat].tok = ntok - 1; at[*nat].delim = d; at[*nat].tabs = tabs; (*nat)++;
    return 0;
}
static int lit_here(const char *s, size_t *pi, struct attente *at, int *nat)
{
    size_t i = *pi;
    for (int k = 0; k < *nat; k++) {
        char *corps = malloc(strlen(s + i) + 1); size_t l = 0; int trouve = 0;
        while (s[i] && !trouve) {
            if (at[k].tabs) while (s[i] == '\t') i++;
            size_t n = strcspn(s + i, "\n");
            if (n == strlen(at[k].delim) && !memcmp(s + i, at[k].delim, n)) trouve = 1;
            else { memcpy(corps + l, s + i, n); l += n; corps[l++] = '\n'; }
            i += n; if (s[i] == '\n') i++;
        }
        if (!trouve) { free(corps); return -1; }
        corps[l] = 0; toks[at[k].tok].mot = corps; free(at[k].delim);
    }
    *nat = 0; *pi = i; return 0;
}
static int lex(const char *s)
{
    ntok = 0; ptok = 0;
    struct attente at[ATTENTE_MAX]; int nat = 0;
    for (size_t i = 0; ; ) {
        while (s[i] == ' ' || s[i] == '\t') i++;
        if (s[i] == '#') { while (s[i] && s[i] != '\n') i++; }
        if (!s[i]) { if (nat) { incomplet = 1; return -1; } ajoute(T_FIN, NULL, -1); return 0; }
        char c = s[i];
        if (c == '\n') { ajoute(T_NL, NULL, -1); i++; if (nat && lit_here(s, &i, at, &nat) < 0) { incomplet = 1; return -1; } continue; }
        if (c == '|') { if (s[i + 1] == '|') { ajoute(T_OR, NULL, -1); i += 2; } else { ajoute(T_PIPE, NULL, -1); i++; } continue; }
        if (c == '&') { if (s[i + 1] == '&') { ajoute(T_AND, NULL, -1); i += 2; } else { ajoute(T_BG, NULL, -1); i++; } continue; }
        if (c == ';') { if (s[i + 1] == ';') { ajoute(T_DSEMI, NULL, -1); i += 2; } else { ajoute(T_SEMI, NULL, -1); i++; } continue; }
        if (c == '(') { ajoute(T_LP, NULL, -1); i++; continue; }
        if (c == ')') { ajoute(T_RP, NULL, -1); i++; continue; }
        if (c == '<' && s[i + 1] == '<') { i += 2; ouvre_here(s, &i, 0, at, &nat); continue; }
        if (c == '<' || c == '>') {
            int fd = c == '<' ? 0 : 1; i++;
            if (c == '>' && s[i] == '>') { i++; ajoute(T_APP, NULL, fd); }
            else if (s[i] == '&') { i++; ajoute(c == '<' ? T_DUPI : T_DUPO, NULL, fd); }
            else ajoute(c == '<' ? T_LT : T_GT, NULL, fd);
            continue;
        }
        /* mot */
        size_t d = i; int ferme = 1;
        while (s[i] && !strchr(" \t\n|&;()<>", s[i])) {
            if (s[i] == '\\' && s[i + 1]) i += 2;
            else if (s[i] == '\'') { i++; while (s[i] && s[i] != '\'') i++; if (!s[i]) ferme = 0; else i++; }
            else if (s[i] == '"') { i++; while (s[i] && s[i] != '"') { if (s[i] == '\\' && s[i + 1]) i++; i++; } if (!s[i]) ferme = 0; else i++; }
            else if (s[i] == '`') { i++; while (s[i] && s[i] != '`') { if (s[i] == '\\' && s[i + 1]) i++; i++; } if (!s[i]) ferme = 0; else i++; }
            else if (s[i] == '$' && s[i + 1] == '(') {
                int prof = 0; i++;
                while (s[i] && prof >= 0) { if (s[i] == '(') prof++; else if (s[i] == ')') { prof--; if (prof == 0) { i++; break; } } i++; }
                if (prof != 0) prof = 1;
                if (prof > 0) ferme = 0;
            }
            else i++;
        }
        if (!ferme) { incomplet = 1; return -1; }
        size_t l = i - d; char *m = malloc(l + 1); memcpy(m, s + d, l); m[l] = 0;
        /* "2>" : un nombre colle a un operateur de redirection */
        if ((s[i] == '<' || s[i] == '>') && l <= 2 && strspn(m, "0123456789") == l) {
            int fd = atoi(m); free(m); char c2 = s[i]; i++;
            if (c2 == '<' && s[i] == '<') { i++; ouvre_here(s, &i, fd, at, &nat); continue; }
            if (c2 == '>' && s[i] == '>') { i++; ajoute(T_APP, NULL, fd); }
            else if (s[i] == '&') { i++; ajoute(c2 == '<' ? T_DUPI : T_DUPO, NULL, fd); }
            else ajoute(c2 == '<' ? T_LT : T_GT, NULL, fd);
            continue;
        }
        ajoute(T_MOT, m, -1);
    }
}
