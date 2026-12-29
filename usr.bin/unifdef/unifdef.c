/* unifdef [-Dnom[=valeur]] [-Unom] [fichier] : retire les blocs #ifdef, #ifndef, #if defined, #if 0
   et #if 1 dont le sort est connu ; les autres conditions restent telles quelles. Code 0 si rien
   n'a change, 1 sinon, 2 en cas d'erreur. */
#include <libc.h>

static struct { const char *nom; size_t lg; int defini; } sym[64];
static int nsym;

static int cherche(const char *s, size_t lg)
{
    for (int i = 0; i < nsym; i++)
        if (sym[i].lg == lg && !strncmp(sym[i].nom, s, lg)) return sym[i].defini;
    return -1;
}

static const char *blancs(const char *p) { while (*p == ' ' || *p == '\t') p++; return p; }
static size_t mot(const char *p) { size_t n = 0; while (isalnum((unsigned char)p[n]) || p[n] == '_') n++; return n; }
static int fin(const char *p) { p = blancs(p); return !*p || *p == '\n' || !strncmp(p, "//", 2) || !strncmp(p, "/*", 2); }

/* valeur d'une condition : 1, 0, ou -1 (inconnue) */
static int evalue(const char *d, size_t ld, const char *p)
{
    p = blancs(p);
    size_t n = mot(p);
    if ((ld == 5 && !strncmp(d, "ifdef", 5)) || (ld == 6 && !strncmp(d, "ifndef", 6))) {
        int v = cherche(p, n);
        return v < 0 ? -1 : (d[2] == 'n' ? !v : v);
    }
    int non = *p == '!';
    if (non) p = blancs(p + 1);
    if ((*p == '0' || *p == '1') && fin(p + 1)) return (*p == '1') ^ non;
    if (strncmp(p, "defined", 7)) return -1;
    p = blancs(p + 7);
    int par = *p == '(';
    if (par) p = blancs(p + 1);
    n = mot(p);
    int v = cherche(p, n);
    p = blancs(p + n);
    if (par && *p++ != ')') return -1;
    return v < 0 || !fin(p) ? -1 : v ^ non;
}

/* etat d'un niveau : garde = la branche courante est ecrite ; connu = les directives sont retirees ;
   pris = une branche vraie a deja ete vue */
static struct { int garde, connu, pris, dehors; } pile[64];

int main(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && (av[i][1] == 'D' || av[i][1] == 'U'); i++) {
        const char *n = av[i] + 2;
        if (!mot(n) || nsym == 64) goto usage;
        sym[nsym].nom = n;
        sym[nsym].lg = mot(n);
        sym[nsym++].defini = av[i][1] == 'D';
    }
    if (ac - i > 1) goto usage;
    FILE *f = i < ac ? fopen(av[i], "r") : stdin;
    if (!f) { perror(av[i]); return 2; }
    char *l = NULL;
    size_t c = 0;
    int niv = 0, ecrit = 1, change = 0;
    while (getline(&l, &c, f) > 0) {
        const char *p = blancs(l), *d = "";
        size_t ld = 0;
        if (*p == '#') { d = blancs(p + 1); ld = mot(d); }
        int ouvre = (ld == 2 && !strncmp(d, "if", 2)) || (ld == 5 && !strncmp(d, "ifdef", 5)) || (ld == 6 && !strncmp(d, "ifndef", 6));
        int elif = ld == 4 && !strncmp(d, "elif", 4), sinon = ld == 4 && !strncmp(d, "else", 4);
        int ferme = ld == 5 && !strncmp(d, "endif", 5), montre = ecrit;
        if (ouvre) {
            if (niv == 63) { dprintf(2, "unifdef: trop de conditions imbriquees\n"); return 2; }
            int v = ecrit ? evalue(d, ld, d + ld) : -1;
            niv++;
            pile[niv].dehors = ecrit;
            pile[niv].connu = v >= 0;
            pile[niv].pris = v == 1;
            pile[niv].garde = v != 0;
            if (v >= 0) montre = 0;
            ecrit = ecrit && pile[niv].garde;
        } else if (elif || sinon || ferme) {
            if (!niv) { dprintf(2, "unifdef: #%.*s sans #if\n", (int)ld, d); return 2; }
            montre = pile[niv].dehors && !pile[niv].connu;
            if (ferme) ecrit = pile[niv--].dehors;
            else if (pile[niv].connu) {
                int v = sinon ? 1 : evalue("if", 2, d + ld);
                if (pile[niv].pris) pile[niv].garde = 0;
                else if (v < 0) { dprintf(2, "unifdef: #elif inconnu apres une condition fausse\n"); return 2; }
                else pile[niv].garde = pile[niv].pris = v;
                ecrit = pile[niv].dehors && pile[niv].garde;
            } else ecrit = pile[niv].dehors;
        }
        if (montre) fputs(l, stdout); else change = 1;
    }
    if (niv) { dprintf(2, "unifdef: #endif manquant\n"); return 2; }
    return fflush(stdout) ? 2 : change;
usage:
    dprintf(2, "usage: unifdef [-Dnom] [-Unom] [fichier]\n");
    return 2;
}
