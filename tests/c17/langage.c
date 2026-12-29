/* champs de bits et _Generic */
#include <stddef.h>
#include <string.h>
#include "verifie.h"
enum coul { ROUGE, VERT, BLEU, NOIR };
struct s { int a : 3; unsigned b : 5; int c : 12; unsigned d : 20; char e; long f : 40; _Bool g : 1; unsigned : 0; enum coul h : 2; unsigned j : 32; };
struct t { char x; int y : 3; char z; };
union w { int a : 3; unsigned b : 12; };
struct anonyme { int n; union { int i; float f; }; struct { char c; int d : 4; }; int z; };
static struct anonyme an = { .f = 1.5f, .d = -3, .z = 8 };
static struct s statique = { -3, 17, -1000, 999999, 'x', -123456789012, 1, NOIR, 4000000000u };
#define NOM(x) _Generic((x), char: 1, signed char: 2, unsigned char: 3, int: 4, unsigned: 5, long: 6, long long: 7, float: 8, double: 9, char *: 10, int *: 11, struct t: 12, default: 0)
int main(void)
{
    VERIFIE(sizeof(struct s) == 24 && sizeof(struct t) == 4 && sizeof(union w) == 4 && offsetof(struct t, z) == 2);
    VERIFIE(statique.a == -3 && statique.b == 17 && statique.c == -1000 && statique.d == 999999 && statique.e == 'x' && statique.f == -123456789012);
    VERIFIE(statique.g == 1 && statique.h == NOIR && statique.j == 4000000000u);
    struct s s; memset(&s, 0, sizeof s);
    s.a = 5; s.b = 33; s.c = 3000; s.d = -1; s.f = 1L << 39; s.g = 7; s.h = 3; s.j = -1;
    VERIFIE(s.a == -3 && s.b == 1 && s.c == -1096 && s.d == 1048575 && s.f == -(1L << 39) && s.g == 1 && s.h == 3 && s.j == 4294967295u);
    VERIFIE((s.a = 7) == -1 && (s.b = 40) == 8);
    s.b = 31; VERIFIE(s.b++ == 31 && s.b == 0 && --s.b == 31 && s.b-- == 31 && ++s.b == 31);
    s.c = 5; s.c <<= 2; s.a = 3; s.a += 1; VERIFIE(s.c == 20 && s.a == -4);
    s.b = 1; VERIFIE(s.b - 2 < 0 && -s.b == -1 && s.d == 1048575 && s.g == 1);
    struct s l = { 1, 2, .d = 4, .e = 'z', .j = 6 }; struct s *p = &l; VERIFIE(p->a == 1 && p->b == 2 && p->c == 0 && p->d == 4 && p->e == 'z' && p->j == 6);
    union w w = { 0 }; w.b = 4095; VERIFIE(w.a == -1);
    char c = 0; signed char sc = 0; unsigned char uc = 0; long long ll = 0; float g = 0; int tab[2]; struct t t = { 0 };
    VERIFIE(NOM(c) == 1 && NOM(sc) == 2 && NOM(uc) == 3 && NOM(c + c) == 4 && NOM(1u) == 5 && NOM(1L) == 6 && NOM(ll) == 7 && NOM(1ll) == 7);
    VERIFIE(NOM(g) == 8 && NOM(g * 2.0) == 9 && NOM("x") == 10 && NOM(tab) == 11 && NOM(t) == 12 && NOM(&t) == 0);
    struct anonyme bn = { .i = 5, .c = 'c', 2, 9 }; VERIFIE(an.f == 1.5f && an.d == -3 && an.z == 8 && an.n == 0 && bn.i == 5 && bn.c == 'c' && bn.d == 2 && bn.z == 9);
    struct { struct { int x, y; } p; int t[3]; int fin; } ch = { .p.y = 2, .t[1] = 5, 6, 7 }; VERIFIE(ch.p.x == 0 && ch.p.y == 2 && ch.t[0] == 0 && ch.t[1] == 5 && ch.t[2] == 6 && ch.fin == 7);
    return BILAN();
}
