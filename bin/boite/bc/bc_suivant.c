/* ---------- analyse : un arbre par instruction ---------- */
enum { BN_NOMBRE, BN_CHAINE, BN_VAR, BN_CASE, BN_SPECIAL, BN_APPEL, BN_FONCTION, BN_BINAIRE, BN_MOINS, BN_NON, BN_ET, BN_OU,
       BN_AFFECTE, BN_AVANT, BN_APRES, BN_EXPR, BN_BLOC, BN_SI, BN_TANT, BN_POUR, BN_BREAK, BN_CONTINUE, BN_RETOUR, BN_QUIT, BN_HALT, BN_VIDE };
struct bn { int genre, op, nom; char *texte; struct bn *a, *b, *c, *d, *suite; };
/* variables, tableaux et fonctions sont designes par une lettre minuscule, ou un nom plus long */
struct bt { nb **v; int n; };
static struct bsym { char *nom; nb *v; struct bt t; struct bn *corps, *params, *autos; } *bsyms;
static int bnsym, bcapsym;
static int bc_symbole(const char *n)
{
    for (int i = 0; i < bnsym; i++) if (!strcmp(bsyms[i].nom, n)) return i;
    if (bnsym == bcapsym) bsyms = realloc(bsyms, (bcapsym = bcapsym * 2 + 32) * sizeof *bsyms);
    memset(&bsyms[bnsym], 0, sizeof *bsyms);
    bsyms[bnsym].nom = strdup(n); bsyms[bnsym].v = bc_petit(0);
    return bnsym++;
}
static struct bn *bc_noeud(int genre, struct bn *a, struct bn *b)
{
    struct bn *n = calloc(1, sizeof *n);
    if (!n) exit(1);
    n->genre = genre; n->a = a; n->b = b;
    return n;
}
/* lexeur */
enum { BL_FIN, BL_LIGNE, BL_NOMBRE, BL_NOM, BL_CHAINE, BL_OP };
static FILE *bc_f; static int bc_lu = -2, bl, bl_n; static char bl_t[2048];
static char **bc_fichiers; static int bc_nf, bc_if;
static int bc_car(void)
{
    if (bc_lu != -2) { int c = bc_lu; bc_lu = -2; return c; }
    for (;;) {
        if (!bc_f) return EOF;
        int c = fgetc(bc_f);
        if (c != EOF) return c;
        if (bc_f == stdin) return EOF;
        fclose(bc_f);
        bc_f = NULL;
        while (!bc_f && bc_if < bc_nf) { if (!(bc_f = fopen(bc_fichiers[bc_if], "r"))) echec(bc_fichiers[bc_if]); bc_if++; }
        if (!bc_f) bc_f = stdin;
        return '\n';
    }
}
static void bc_suivant(void)
{
    int c;
    bl_n = 0;
    for (;;) {
        c = bc_car();
        if (c == ' ' || c == '\t' || c == '\r') continue;
        if (c == '\\') { int d = bc_car(); if (d == '\n') continue; bc_lu = d; }
        if (c == '#') { while (c != '\n' && c != EOF) c = bc_car(); }
        if (c == '/') {
            int d = bc_car();
            if (d == '*') {
                for (int p = 0; (d = bc_car()) != EOF && !(p == '*' && d == '/'); p = d) {}
                continue;
            }
            bc_lu = d;
        }
        break;
    }
    if (c == EOF) { bl = BL_FIN; return; }
    if (c == '\n') { bl = BL_LIGNE; return; }
    if (isdigit(c) || (c >= 'A' && c <= 'F') || c == '.') {
        while (isdigit(c) || (c >= 'A' && c <= 'F') || c == '.' || c == '\\') {
            if (c == '\\') { if ((c = bc_car()) != '\n') break; }
            else if (bl_n < (int)sizeof bl_t - 1) bl_t[bl_n++] = c;
            c = bc_car();
        }
        bc_lu = c; bl_t[bl_n] = 0; bl = BL_NOMBRE;
        return;
    }
    if (islower(c)) {
        while (islower(c) || isdigit(c) || c == '_') { if (bl_n < 64) bl_t[bl_n++] = c; c = bc_car(); }
        bc_lu = c; bl_t[bl_n] = 0; bl = BL_NOM;
        return;
    }
    if (c == '"') {
        while ((c = bc_car()) != '"' && c != EOF) if (bl_n < (int)sizeof bl_t - 1) bl_t[bl_n++] = c;
        bl_t[bl_n] = 0; bl = BL_CHAINE;
        return;
    }
    bl_t[0] = c; bl_n = 1;
    int d = bc_car();
    if ((d == '=' && strchr("=<>!+-*/%^", c)) || (d == c && strchr("+-&|", c))) bl_t[bl_n++] = d; else bc_lu = d;
    bl_t[bl_n] = 0; bl = BL_OP;
}
