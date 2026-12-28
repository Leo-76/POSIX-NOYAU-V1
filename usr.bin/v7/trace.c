/* graph, plot, spline */
#include "v7outils.h"
#include <plot.h>
#include <math.h>

#define NPOINTS 2000
static double px[NPOINTS], py[NPOINTS];
static int lit_points(void)
{
    char *t = NULL;
    size_t k = 0;
    int n = 0;
    while (n < NPOINTS && ligne(stdin, &t, &k)) {
        char *p, *q;
        double x = strtod(t, &p), y = strtod(p, &q);
        if (p == t || q == p) continue;
        px[n] = x; py[n++] = y;
    }
    free(t);
    return n;
}
/* graph : relie les couples "x y" lus sur l'entree, mis a l'echelle de 0 a 999 */
COMMANDE(graph)
{
    (void)ac; (void)av;
    int n = lit_points();
    if (!n) { dprintf(2, "graph: aucun point\n"); return 1; }
    double x0 = px[0], x1 = px[0], y0 = py[0], y1 = py[0];
    for (int i = 1; i < n; i++) {
        if (px[i] < x0) x0 = px[i];
        if (px[i] > x1) x1 = px[i];
        if (py[i] < y0) y0 = py[i];
        if (py[i] > y1) y1 = py[i];
    }
    double lx = x1 > x0 ? x1 - x0 : 1, ly = y1 > y0 ? y1 - y0 : 1;
    char bornes[128];
    openpl(); erase(); space(0, 0, 999, 999);
    line(0, 0, 999, 0); line(0, 0, 0, 999);
    for (int i = 0; i < n; i++) {
        int x = (px[i] - x0) / lx * 999, y = (py[i] - y0) / ly * 999;
        if (i) cont(x, y); else move(x, y), point(x, y);
    }
    move(20, 999);
    snprintf(bornes, sizeof bornes, "x %g..%g  y %g..%g", x0, x1, y0, y1);
    label(bornes);
    closepl();
    return 0;
}

/* plot : dessine les ordres sur une grille de caracteres */
static int lg = 72, ht = 22, ex0, ey0, ex1 = 999, ey1 = 999;
static char grille[60][161];
static void met(int cx, int cy, char c) { if (cx >= 0 && cx < lg && cy >= 0 && cy < ht) grille[cy][cx] = c; }
static int cx_(int x) { return ex1 == ex0 ? 0 : (int)((long)(x - ex0) * (lg - 1) / (ex1 - ex0)); }
static int cy_(int y) { return ey1 == ey0 ? 0 : ht - 1 - (int)((long)(y - ey0) * (ht - 1) / (ey1 - ey0)); }
static void trait(int x0, int y0, int x1, int y1)
{
    int a = cx_(x0), b = cy_(y0), c = cx_(x1), d = cy_(y1);
    int dx = abs(c - a), dy = -abs(d - b), sx = a < c ? 1 : -1, sy = b < d ? 1 : -1, e = dx + dy;
    char m = !dy ? '-' : !dx ? '|' : '*';
    for (;;) {
        met(a, b, m);
        if (a == c && b == d) break;
        int f = 2 * e;
        if (f >= dy) e += dy, a += sx;
        if (f <= dx) e += dx, b += sy;
    }
}
static int mot(void) { int a = getchar(), b = getchar(); return (short)((a & 255) | (b & 255) << 8); }
static void montre(void)
{
    int fin = ht;
    while (fin && (int)strspn(grille[fin - 1], " ") == lg) fin--;
    for (int y = 0; y < fin; y++) {
        int n = lg;
        while (n && grille[y][n - 1] == ' ') n--;
        printf("%.*s\n", n, grille[y]);
    }
}
static void efface(void) { for (int y = 0; y < ht; y++) memset(grille[y], ' ', lg), grille[y][lg] = 0; }
COMMANDE(plot)
{
    if (ac == 3) lg = atoi(av[1]), ht = atoi(av[2]);
    if ((ac != 1 && ac != 3) || lg < 10 || lg > 160 || ht < 5 || ht > 60) { dprintf(2, "usage: plot [colonnes lignes]\n"); return 2; }
    int c, x = 0, y = 0, dessine = 0;
    efface();
    while ((c = getchar()) != EOF) {
        dessine = 1;
        if (c == 'e') { efface(); dessine = 0; }
        else if (c == 's') { ex0 = mot(); ey0 = mot(); ex1 = mot(); ey1 = mot(); }
        else if (c == 'm') { x = mot(); y = mot(); }
        else if (c == 'n') { int a = mot(), b = mot(); trait(x, y, a, b); x = a; y = b; }
        else if (c == 'l') { int a = mot(), b = mot(), d = mot(), e = mot(); trait(a, b, d, e); x = d; y = e; }
        else if (c == 'p') { x = mot(); y = mot(); met(cx_(x), cy_(y), 'o'); }
        else if (c == 'c') {
            int a = mot(), b = mot(), r = mot();
            for (int i = 0; i < 360; i += 3) met(cx_(a + (int)(r * cos(i * M_PI / 180))), cy_(b + (int)(r * sin(i * M_PI / 180))), '*');
        } else if (c == 't') {
            int k = cx_(x), d;
            while ((d = getchar()) != EOF && d != '\n') met(k++, cy_(y), d);
        } else { dprintf(2, "plot: ordre inconnu\n"); return 1; }
    }
    if (dessine) montre();
    return 0;
}

/* spline : courbe lisse (spline cubique naturelle) a travers des points d'abscisses croissantes */
COMMANDE(spline)
{
    int nb = 100;
    if (ac == 3 && !strcmp(av[1], "-n")) nb = atoi(av[2]);
    if ((ac != 1 && ac != 3) || nb < 1 || nb > 100000) { dprintf(2, "usage: spline [-n intervalles]\n"); return 2; }
    int n = lit_points();
    static double d[NPOINTS], u[NPOINTS];
    for (int i = 1; i < n; i++) if (px[i] <= px[i - 1]) { dprintf(2, "spline: les abscisses doivent croitre\n"); return 1; }
    if (n < 3) { dprintf(2, "spline: il faut trois points au moins\n"); return 1; }
    d[0] = u[0] = 0;
    for (int i = 1; i < n - 1; i++) {
        double s = (px[i] - px[i - 1]) / (px[i + 1] - px[i - 1]), p = s * d[i - 1] + 2;
        d[i] = (s - 1) / p;
        u[i] = (6 * ((py[i + 1] - py[i]) / (px[i + 1] - px[i]) - (py[i] - py[i - 1]) / (px[i] - px[i - 1])) / (px[i + 1] - px[i - 1]) - s * u[i - 1]) / p;
    }
    d[n - 1] = 0;
    for (int i = n - 2; i >= 0; i--) d[i] = d[i] * d[i + 1] + u[i];
    for (int k = 0, i = 0; k <= nb; k++) {
        double x = px[0] + (px[n - 1] - px[0]) * k / nb;
        while (i < n - 2 && x > px[i + 1]) i++;
        double h = px[i + 1] - px[i], a = (px[i + 1] - x) / h, b = 1 - a;
        printf("%g %g\n", x, a * py[i] + b * py[i + 1] + ((a * a * a - a) * d[i] + (b * b * b - b) * d[i + 1]) * h * h / 6);
    }
    return 0;
}
