/* definitions a l'ancienne et const/volatile dans _Generic */
#include <stdarg.h>
#include "verifie.h"
struct p { int x, y; };
static int somme(a, b)
    int a, b;
{ return a + b; }
static double moyenne(a, b, c, d)
    float b; char c; double a; struct p d;
{ return a + b + c + d.x + d.y + sizeof b; }
static long implicite(x, y) long y; { return x * 1000 + y; }
static float avec_prototype(float f, short s);
static float avec_prototype(f, s) float f; short s; { return f * s; }
static int beaucoup(a, b, c, d, e, f, g, h) int a, b, c, d, e, f; float g; unsigned char h; { return a + b + c + d + e + f + (int)(g * 2) + h; }
static int fact(n) int n; { return n < 2 ? 1 : n * fact(n - 1); }
#define Q(x) _Generic((x), int *: 1, const int *: 2, volatile int *: 3, const volatile int *: 4, int **: 5, const int **: 6, int *const *: 7, default: 0)
typedef const int cint;
struct s { int m; };
int main(void)
{
    float f = 1.5f; char c = 2; struct p p = { 3, 4 };
    VERIFIE(somme(2, 3) == 5);
    VERIFIE(moyenne(1.0, f, c, p) == 15.5);
    VERIFIE(implicite(4, 5L) == 4005);
    VERIFIE(avec_prototype(2.5, 4) == 10.0f);
    VERIFIE(beaucoup(1, 2, 3, 4, 5, 6, f, 200) == 224);
    VERIFIE(fact(5) == 120);
    int i = 0; const int ci = 0; volatile int vi = 0; const volatile int cv = 0; cint di = 7;
    VERIFIE(Q(&i) == 1 && Q(&ci) == 2 && Q(&vi) == 3 && Q(&cv) == 4 && Q(&di) == 2);
    int *pi = &i; const int *pc = &ci; int *const *pk = &pi;
    VERIFIE(Q(&pi) == 5 && Q(&pc) == 6 && Q(pk) == 7);
    VERIFIE(_Generic(ci, int: 1, default: 0) == 1 && _Generic(di + 0, int: 1, default: 0) == 1);
    const struct s cs = { 3 }; struct s ms; ms = cs;
    VERIFIE(ms.m == 3 && _Generic(&cs.m, const int *: 1, default: 0) == 1 && _Generic(&cs, const struct s *: 1, struct s *: 2) == 1);
    VERIFIE(_Generic(&ms, const struct s *: 1, struct s *: 2) == 2);
    char *const fixe = 0; VERIFIE(_Generic(&fixe, char **: 1, char *const *: 2) == 2);
    return BILAN();
}
