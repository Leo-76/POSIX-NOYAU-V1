/* pointeurs, tableaux, structures, unions, initialiseurs, preprocesseur */
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "verifie.h"
#define N 8
#define CARRE(x) ((x) * (x))
#define COLLE(a, b) a##b
#define TEXTE(x) #x
#define ETENDU(x) TEXTE(x)
#define LISTE(...) { __VA_ARGS__ }
#define X(n) n,
#define COULEURS X(ROUGE) X(VERT) X(BLEU)
enum couleur { COULEURS NC };
enum { DIX = 10, ONZE, GRAND = 1 << 20 };
struct point { int x, y; };
struct rect { struct point a, b; char nom[8]; };
union mot { unsigned u; unsigned char o[4]; };
struct noeud { int v; struct noeud *suiv; };
typedef struct { char c; long l; short s; } melange;
struct anonyme { int genre; union { int i; char *s; }; };
int globale = 5, tableau_g[] = { 1, 2, 3, 4 }, *adresse_g = &tableau_g[2], nulle[100];
static const char *noms[] = { "un", "deux", "trois" };
static char texte_g[] = "bonjour", *p_g = texte_g + 3;
static struct rect rect_g = { { 1, 2 }, { .y = 4, .x = 3 }, "r" };
static struct { int (*f)(const char *); size_t *n; } table_g = { atoi, 0 };
static int creux[10] = { [3] = 7, 8, [9] = 1 };
static int matrice[2][3] = { 1, 2, 3, 4, 5 };
static long compteur(void) { static long n = 100; return ++n; }
static void echange(int *a, int *b) { int t = *a; *a = *b; *b = t; }
static int compare(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int somme_tab(int n, int t[]) { int s = 0; while (n--) s += *t++; return s; }
int main(void)
{
    int t[N], i, *p, m[3][4];
    for (i = 0; i < N; i++) t[i] = CARRE(N - i);
    qsort(t, N, sizeof *t, compare);
    VERIFIE(t[0] == 1 && t[N - 1] == 64 && somme_tab(N, t) == 204);
    p = t + 2; VERIFIE(*p == 9 && p[1] == 16 && p - t == 2 && *(p - 1) == 4 && p > t);
    p++; p += 2; VERIFIE(*p == 36 && *p-- == 36 && *p == 25 && 1[t] == 4);
    echange(&t[0], &t[1]); VERIFIE(t[0] == 4 && t[1] == 1);
    for (i = 0; i < 12; i++) m[i / 4][i % 4] = i;
    VERIFIE(m[2][3] == 11 && sizeof m == 48 && *(*(m + 1) + 2) == 6);
    int (*ligne)[4] = m + 1; VERIFIE((*ligne)[0] == 4 && ligne[1][1] == 9);
    VERIFIE(globale == 5 && adresse_g == tableau_g + 2 && *adresse_g == 3 && nulle[99] == 0 && sizeof tableau_g == 16);
    VERIFIE(!strcmp(noms[2], "trois") && !strcmp(p_g, "jour") && sizeof texte_g == 8);
    VERIFIE(rect_g.a.y == 2 && rect_g.b.x == 3 && rect_g.b.y == 4 && !strcmp(rect_g.nom, "r"));
    VERIFIE(table_g.f("123") == 123 && table_g.n == NULL);
    VERIFIE(creux[0] == 0 && creux[3] == 7 && creux[4] == 8 && creux[9] == 1 && matrice[1][1] == 5 && matrice[1][2] == 0);
    VERIFIE(compteur() == 101 && compteur() == 102);
    int loc[] = { globale, globale + 1 }; char mot_loc[6] = "ab";
    struct point pts[] = { { 1, 2 }, 3, 4, { .y = 9 } };
    VERIFIE(loc[1] == 6 && mot_loc[1] == 'b' && mot_loc[5] == 0 && sizeof pts / sizeof *pts == 3 && pts[1].y == 4 && pts[2].x == 0 && pts[2].y == 9);
    struct rect r = rect_g, *pr = &r;
    pr->a.x = 50; VERIFIE(r.a.x == 50 && rect_g.a.x == 1 && pr->b.y == 4);
    r = rect_g; VERIFIE(r.a.x == 1);
    struct point q = r.b; VERIFIE(q.x == 3 && q.y == 4);
    union mot w; w.u = 0x01020304; VERIFIE(w.o[0] == 4 && w.o[3] == 1 && sizeof w == 4);
    VERIFIE(sizeof(melange) == 24 && offsetof(melange, l) == 8 && offsetof(melange, s) == 16);
    struct anonyme an; an.genre = 1; an.i = 77; VERIFIE(an.i == 77 && sizeof an == 16);
    struct noeud *tete = NULL;
    for (i = 1; i <= 100; i++) { struct noeud *n = malloc(sizeof *n); n->v = i; n->suiv = tete; tete = n; }
    int s = 0; while (tete) { struct noeud *n = tete->suiv; s += tete->v; free(tete); tete = n; }
    VERIFIE(s == 5050);
    VERIFIE(ROUGE == 0 && BLEU == 2 && NC == 3 && ONZE == 11 && GRAND == 1048576);
    int COLLE(va, leur) = 3; VERIFIE(valeur == 3);
    VERIFIE(!strcmp(TEXTE(a + "b"), "a + \"b\"") && !strcmp(ETENDU(N), "8") && !strcmp(__func__, "main"));
    int v[] = LISTE(1, 2, 3); VERIFIE(v[2] == 3);
#if defined(N) && N * 2 == 16 && !defined AUCUN
    i = 1;
#elif 1
    i = 2;
#else
# error impossible
#endif
    VERIFIE(i == 1);
    char tampon[64]; snprintf(tampon, sizeof tampon, "%s-%03d-%lx-%c", "ab", 7, 255L, 'z'); VERIFIE(!strcmp(tampon, "ab-007-ff-z"));
    return BILAN();
}
