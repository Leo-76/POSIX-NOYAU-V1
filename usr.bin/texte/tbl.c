/* tbl : les tableaux entre .TS et .TE deviennent des colonnes de texte ; le reste passe tel quel.
   Options : allbox, box, tab(c). Format : l r c n, derniere ligne terminee par un point. */
#include "texte.h"

#define COLONNES 16
#define LIGNES 256
static int etat, cadre, grille, nformats, nl;
static char sep = '\t';
static char formats[16][COLONNES + 1];
static char *rang[LIGNES][COLONNES];
static char trait[LIGNES];

static size_t largeur_de(const char *s)
{
    size_t n = 0;
    for (; *s; s++) if ((*s & 0xC0) != 0x80) n++;      /* caracteres, pas octets */
    return n;
}
static void barre(const size_t *l, int nc)
{
    if (cadre) putchar('+');
    for (int c = 0; c < nc; c++) {
        for (size_t i = 0; i < l[c] + 2; i++) putchar('-');
        if (c < nc - 1) putchar(cadre ? '+' : '-');
    }
    if (cadre) putchar('+');
    putchar('\n');
}
static void sort_tableau(void)
{
    int nc = 0;
    size_t l[COLONNES] = { 0 }, entier[COLONNES] = { 0 }, decimales[COLONNES] = { 0 };
    for (int i = 0; i < nformats; i++) if ((int)strlen(formats[i]) > nc) nc = strlen(formats[i]);
    for (int r = 0; r < nl; r++) for (int c = 0; c < nc; c++) {
        const char *s = rang[r][c] ? rang[r][c] : "";
        const char *f = formats[r < nformats ? r : nformats - 1];
        if ((c < (int)strlen(f) ? f[c] : 'l') == 'n') {
            const char *p = strchr(s, ',');
            if (!p) p = strchr(s, '.');
            size_t e = p ? (size_t)(p - s) : strlen(s), d = strlen(s) - e;
            if (e > entier[c]) entier[c] = e;
            if (d > decimales[c]) decimales[c] = d;
            if (entier[c] + decimales[c] > l[c]) l[c] = entier[c] + decimales[c];
        }
        if (largeur_de(s) > l[c]) l[c] = largeur_de(s);
    }
    puts(".nf");
    if (cadre) barre(l, nc);
    for (int r = 0; r < nl; r++) {
        if (trait[r]) { barre(l, nc); continue; }
        const char *f = formats[r < nformats ? r : nformats - 1];
        if (cadre) putchar('|');
        for (int c = 0; c < nc; c++) {
            const char *s = rang[r][c] ? rang[r][c] : "";
            char genre = c < (int)strlen(f) ? f[c] : 'l';
            size_t vide = l[c] - largeur_de(s), avant = 0;
            if (genre == 'r') avant = vide;
            else if (genre == 'c') avant = vide / 2;
            else if (genre == 'n') {
                const char *p = strchr(s, ',');
                if (!p) p = strchr(s, '.');
                size_t e = p ? (size_t)(p - s) : strlen(s);
                avant = entier[c] - e + (l[c] - entier[c] - decimales[c]);
                if (avant > vide) avant = vide;
            }
            printf(" %*s%s%*s ", (int)avant, "", s, (int)(vide - avant), "");
            if (c < nc - 1) putchar(grille ? '|' : ' ');
        }
        if (cadre) putchar('|');
        putchar('\n');
        if (grille && r < nl - 1 && !trait[r + 1]) barre(l, nc);
    }
    if (cadre) barre(l, nc);
    puts(".fi");
    for (int r = 0; r < nl; r++) { for (int c = 0; c < COLONNES; c++) free(rang[r][c]), rang[r][c] = NULL; trait[r] = 0; }
}
static void une_ligne(char *s)
{
    size_t n = strlen(s);
    if (!etat) {
        if (!strncmp(s, ".TS", 3)) { etat = 1; cadre = grille = nformats = nl = 0; sep = '\t'; }
        else puts(s);
        return;
    }
    if (!strncmp(s, ".TE", 3)) { if (nformats) sort_tableau(); etat = 0; return; }
    if (etat == 1 && n && s[n - 1] == ';') {
        if (strstr(s, "allbox")) cadre = grille = 1;
        else if (strstr(s, "box")) cadre = 1;
        char *t = strstr(s, "tab(");
        if (t && t[4]) sep = t[4];
        return;
    }
    if (etat < 3) {                                        /* le format */
        etat = 2;
        if (nformats < 16) {
            int k = 0;
            for (char *p = s; *p; p++) if (strchr("lrcnLRCN", *p) && k < COLONNES) formats[nformats][k++] = tolower(*p);
            formats[nformats][k] = 0;
            if (k) nformats++;
        }
        if (n && s[n - 1] == '.') etat = 3;
        return;
    }
    if (nl >= LIGNES) return;
    if (!strcmp(s, "_") || !strcmp(s, "=")) { trait[nl++] = 1; return; }
    for (int c = 0; c < COLONNES; c++) {
        char *f = strchr(s, sep);
        rang[nl][c] = strndup(s, f ? (size_t)(f - s) : strlen(s));
        if (!f) break;
        s = f + 1;
    }
    nl++;
}
int cmd_tbl(int ac, char **av)
{
    etat = 0;
    return sur_entrees(ac, av, 1, une_ligne);
}
