/* diff3 a base b : compare trois textes en prenant le deuxieme comme ancetre commun. Chaque bloc
   annonce qui differe : ====1 (seul le premier), ====2, ====3, ou ==== (les trois). */
#include "v7outils.h"

struct texte { char **l; int n; };

static int lit(const char *nom, struct texte *t)
{
    FILE *f = fopen(nom, "r");
    if (!f) { perror(nom); return -1; }
    char *s = NULL;
    size_t k = 0;
    while (ligne(f, &s, &k)) {
        t->l = plus(t->l, (t->n + 1) * sizeof *t->l);
        t->l[t->n++] = strdup(s);
    }
    fclose(f);
    return 0;
}
/* pour chaque ligne de la base, la ligne de x qui lui correspond (plus longue suite commune), ou -1 */
static int *appaire(const struct texte *base, const struct texte *x)
{
    int n = base->n, m = x->n;
    if ((long)(n + 1) * (m + 1) > 4000000) { dprintf(2, "diff3: fichiers trop grands (environ 2000 lignes)\n"); exit(2); }
    int *t = plus(NULL, (size_t)(n + 1) * (m + 1) * sizeof *t), *r = plus(NULL, (n + 1) * sizeof *r);
#define T(i, j) t[(i) * (m + 1) + (j)]
    for (int i = n; i >= 0; i--)
        for (int j = m; j >= 0; j--) {
            if (i == n || j == m) T(i, j) = 0;
            else if (!strcmp(base->l[i], x->l[j])) T(i, j) = T(i + 1, j + 1) + 1;
            else T(i, j) = T(i + 1, j) > T(i, j + 1) ? T(i + 1, j) : T(i, j + 1);
        }
    for (int i = 0, j = 0; i < n; i++) {
        r[i] = -1;
        while (j < m && strcmp(base->l[i], x->l[j]) && T(i, j + 1) >= T(i + 1, j)) j++;
        if (j < m && !strcmp(base->l[i], x->l[j])) r[i] = j++;
    }
    free(t);
    return r;
}
static int pareil(const struct texte *a, int a0, int a1, const struct texte *b, int b0, int b1)
{
    if (a1 - a0 != b1 - b0) return 0;
    for (int i = 0; i < a1 - a0; i++) if (strcmp(a->l[a0 + i], b->l[b0 + i])) return 0;
    return 1;
}
static void bloc(int num, const struct texte *t, int de, int a)
{
    if (de == a) printf("%d:%da\n", num, de);
    else if (a == de + 1) printf("%d:%dc\n", num, a);
    else printf("%d:%d,%dc\n", num, de + 1, a);
    for (int i = de; i < a; i++) printf("  %s\n", t->l[i]);
}
COMMANDE(diff3)
{
    if (ac != 4) { dprintf(2, "usage: diff3 fichier1 base fichier3\n"); return 2; }
    struct texte a = { 0 }, o = { 0 }, b = { 0 };
    if (lit(av[1], &a) || lit(av[2], &o) || lit(av[3], &b)) return 2;
    int *pa = appaire(&o, &a), *pb = appaire(&o, &b), differences = 0;
    for (int i = 0, x = 0, y = 0; i <= o.n; i++) {
        /* un point stable : une ligne de la base presente dans les deux autres */
        if (i < o.n && (pa[i] < 0 || pb[i] < 0)) continue;
        int i0 = i;
        while (i0 > 0 && (pa[i0 - 1] < 0 || pb[i0 - 1] < 0)) i0--;
        int fx = i < o.n ? pa[i] : a.n, fy = i < o.n ? pb[i] : b.n;
        if (i > i0 || fx > x || fy > y) {
            int ab = pareil(&a, x, fx, &o, i0, i), bb = pareil(&b, y, fy, &o, i0, i);
            if (!ab || !bb) {
                differences = 1;
                puts(ab ? "====3" : bb ? "====1" : pareil(&a, x, fx, &b, y, fy) ? "====2" : "====");
                bloc(1, &a, x, fx); bloc(2, &o, i0, i); bloc(3, &b, y, fy);
            }
        }
        x = fx + 1; y = fy + 1;
    }
    return differences;
}
