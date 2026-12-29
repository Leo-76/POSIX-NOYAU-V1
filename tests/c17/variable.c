/* tableaux de taille variable */
#include <string.h>
#include "verifie.h"
static int appels;
static int compte(int n) { appels++; return n; }
static int somme(int n, int t[n]) { int s = 0; for (int i = 0; i < n; i++) s += t[i]; return s; }
static int trace(int n, int m[n][n]) { int s = 0; for (int i = 0; i < n; i++) s += m[i][i]; return s + (int)sizeof m[0]; }
static int dernier(int l, int c, const int (*p)[c]) { p += l - 1; return (*p)[c - 1]; }
static void remplit(int l, int c, int m[l][c]) { for (int i = 0; i < l; i++) for (int j = 0; j < c; j++) m[i][j] = 10 * i + j; }
static int boucle(int n)
{
    char *premier = 0;
    int bon = 1;
    for (int i = 0; i < 2000; i++) {
        char t[n];
        if (!premier) premier = t; else bon &= t == premier;       /* la place est rendue a chaque tour */
        memset(t, 1, n);
        if (i % 3 == 0) continue;
        if (i == 1500) break;
    }
    int k = 0;
encore:
    {
        char u[n + k % 2];
        u[0] = 0;
        if (!premier) return 0;
        static char *vu;
        if (!k) vu = u; else if (!(k % 2)) bon &= u == vu;
        if (++k < 100) goto encore;
    }
    switch (n & 1) { case 0: { int v[n]; v[n - 1] = 3; bon &= v[n - 1] == 3; break; } default: break; }
    do { int w[n]; w[0] = 1; bon &= w[0]; } while (0);
    return bon;
}
static int recursif(int n) { if (!n) return 0; int t[n]; for (int i = 0; i < n; i++) t[i] = n; return t[n - 1] + recursif(n - 1) + t[0] - n; }
int main(void)
{
    int n = 5;
    int t[n];
    for (int i = 0; i < n; i++) t[i] = i;
    VERIFIE(sizeof t == 20 && sizeof t / sizeof t[0] == 5 && somme(n, t) == 10);
    n = 100;
    VERIFIE(sizeof t == 20);                       /* la taille est fixee a la declaration */
    int m[compte(3)][compte(4)];
    VERIFIE(appels == 2 && sizeof m == 48 && sizeof m[0] == 16);
    remplit(3, 4, m);
    VERIFIE(m[2][3] == 23 && *(*(m + 1) + 2) == 12 && &m[2] - &m[0] == 2 && dernier(3, 4, m) == 23);
    int (*p)[sizeof m[0] / sizeof(int)] = m;
    int c = 4;
    int (*q)[c] = m;
    q++; VERIFIE((*q)[0] == 10); ++q; VERIFIE(q[0][1] == 21); q--; VERIFIE(**q == 10); q += 1; VERIFIE(**q == 20); VERIFIE(p[1][1] == 11);
    int carre[c][c]; memset(carre, 0, sizeof carre); for (int i = 0; i < c; i++) carre[i][i] = i + 1;
    VERIFIE(trace(c, carre) == 26);
    typedef long ligne[c + 1];
    c = 9; ligne a, b;
    VERIFIE(sizeof(ligne) == 40 && sizeof a == 40 && sizeof b == 40 && sizeof(int[c]) == 36);
    int fixe[3][c]; fixe[2][8] = 7; VERIFIE(sizeof fixe == 108 && fixe[2][8] == 7);
    int avant = 11;
    { char gros[c * 8000]; gros[0] = 1; gros[c * 8000 - 1] = 2; VERIFIE(gros[0] + gros[sizeof gros - 1] == 3); }
    VERIFIE(avant == 11 && boucle(64) && boucle(7));
    VERIFIE(recursif(20) == 210);
    return BILAN();
}
