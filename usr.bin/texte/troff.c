/* troff : mise en page en PostScript, police Courier (chaque caractere a la meme chasse).
   Requetes : .br .sp .ce .in .ti .ll .nf .fi .ad .na .bp .ft, et \fR \fB \fI. */
#include "texte.h"

#define PAS 12                  /* hauteur de ligne en points ; caractere de 10 points, 6 de large */
#define HAUT 780
#define BAS 60
#define MARGE 72
struct car { unsigned char c, police; };
static struct car ligne_[512];
static int n, ll = 78, retrait, ti = -1, remplit = 1, justifie = 1, centrees, police = 1, y = HAUT, page;

static void page_nouvelle(void)
{
    if (page) puts("showpage");
    printf("%%%%Page: %d %d\n", page + 1, page + 1);
    page++;
    y = HAUT;
}
/* une ligne composee ; espaces : largeur ajoutee a chaque blanc, en points */
static void pose(const struct car *t, int longueur, int colonne, int justifier)
{
    if (!page || y < BAS) page_nouvelle();
    int blancs = 0;
    for (int i = 0; i < longueur; i++) blancs += t[i].c == ' ';
    double extra = justifier && blancs && ll - colonne > longueur ? 6.0 * (ll - colonne - longueur) / blancs : 0;
    double x = MARGE + 6 * colonne;
    for (int i = 0; i < longueur; ) {
        if (t[i].c == ' ') { x += 6 + extra; i++; continue; }
        int k = i;
        printf("F%d setfont %.1f %d moveto (", t[i].police, x, y);
        for (; k < longueur && t[k].c != ' ' && t[k].police == t[i].police; k++) {
            if (t[k].c == '(' || t[k].c == ')' || t[k].c == '\\') printf("\\%c", t[k].c);
            else if (t[k].c < 32 || t[k].c > 126) printf("\\%03o", t[k].c);
            else putchar(t[k].c);
        }
        puts(") show");
        x += 6 * (k - i);
        i = k;
    }
    y -= PAS;
}
static int marge(void) { int m = ti >= 0 ? ti : retrait; ti = -1; return m; }
static void rompt(void)
{
    if (n) pose(ligne_, n, marge(), 0);
    n = 0;
}
static void mot(const struct car *t, int longueur)
{
    int place = ll - (ti >= 0 ? ti : retrait);
    if (n && n + 1 + longueur > place) {
        pose(ligne_, n, marge(), justifie);
        n = 0;
    }
    if (n) ligne_[n++] = (struct car){ ' ', 1 };
    for (int i = 0; i < longueur && n < 511; i++) ligne_[n++] = t[i];
}
/* les caracteres d'une ligne du source, avec leur police ; l'UTF-8 latin devient ISO 8859-1 */
static int lit(const char *s, struct car *t)
{
    int k = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p && k < 500; p++) {
        unsigned c = *p;
        if (c == '\\' && p[1] == 'f' && p[2]) { police = p[2] == 'B' ? 2 : p[2] == 'I' ? 3 : 1; p += 2; continue; }
        if (c == '\\' && p[1]) c = *++p == 'e' ? '\\' : *p;
        else if ((c == 0xC2 || c == 0xC3) && (p[1] & 0xC0) == 0x80) c = ((c & 3) << 6) | (p[1] & 0x3F), p++;
        t[k++] = (struct car){ c == '\t' ? ' ' : c, (unsigned char)police };
    }
    return k;
}
static int valeur(const char *s, int courant, int defaut)
{
    while (*s == ' ') s++;
    if (!*s) return defaut;
    if (*s == '+') return courant + atoi(s + 1);
    if (*s == '-') return courant - atoi(s + 1);
    return atoi(s);
}
static void requete(const char *s)
{
    const char *a = s + 1;
    while (*a && *a != ' ') a++;
    if (!strncmp(s, "br", 2)) rompt();
    else if (!strncmp(s, "sp", 2)) { rompt(); int k = valeur(a, 0, 1); if (page) y -= PAS * (k > 0 ? k : 0); }
    else if (!strncmp(s, "bp", 2)) { rompt(); y = 0; }
    else if (!strncmp(s, "ce", 2)) { rompt(); centrees = valeur(a, 0, 1); }
    else if (!strncmp(s, "in", 2)) { rompt(); retrait = valeur(a, retrait, 0); }
    else if (!strncmp(s, "ti", 2)) { rompt(); ti = valeur(a, retrait, 0); }
    else if (!strncmp(s, "ll", 2)) ll = valeur(a, ll, 78);
    else if (!strncmp(s, "nf", 2)) { rompt(); remplit = 0; }
    else if (!strncmp(s, "fi", 2)) { rompt(); remplit = 1; }
    else if (!strncmp(s, "ad", 2)) justifie = 1;
    else if (!strncmp(s, "na", 2)) justifie = 0;
    else if (!strncmp(s, "ft", 2)) { while (*a == ' ') a++; police = *a == 'B' ? 2 : *a == 'I' ? 3 : 1; }
    if (ll < 10 || ll > 78) ll = 78;
    if (retrait < 0 || retrait >= ll) retrait = 0;
}
static void une_ligne(char *s)
{
    static struct car t[512];
    if (*s == '.') { requete(s + 1); return; }
    int longueur = lit(s, t);
    if (centrees > 0) {
        centrees--;
        pose(t, longueur, longueur < ll ? (ll - longueur) / 2 : 0, 0);
    } else if (!remplit) pose(t, longueur, retrait, 0);
    else if (!longueur) { rompt(); if (page) y -= PAS; }
    else {
        if (t[0].c == ' ') rompt();
        for (int i = 0; i < longueur; ) {
            while (i < longueur && t[i].c == ' ') i++;
            int k = i;
            while (k < longueur && t[k].c != ' ') k++;
            if (k > i) mot(t + i, k - i);
            i = k;
        }
    }
}
int cmd_troff(int ac, char **av)
{
    puts("%!PS-Adobe-3.0");
    puts("/latin { findfont dup length dict begin { 1 index /FID ne { def } { pop pop } ifelse } forall /Encoding ISOLatin1Encoding def currentdict end definefont } def");
    puts("/F1 /Courier-L /Courier latin 10 scalefont def");
    puts("/F2 /CourierB-L /Courier-Bold latin 10 scalefont def");
    puts("/F3 /CourierI-L /Courier-Oblique latin 10 scalefont def");
    int r = sur_entrees(ac, av, 1, une_ligne);
    rompt();
    if (page) puts("showpage");
    printf("%%%%Pages: %d\n%%%%EOF\n", page);
    return r;
}
