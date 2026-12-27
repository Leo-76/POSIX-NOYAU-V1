/* arithmetique, conversions, operateurs et controle */
#include <stdint.h>
#include <limits.h>
#include "verifie.h"
static int fact(int n) { return n < 2 ? 1 : n * fact(n - 1); }
static long somme8(long a, long b, long c, long d, long e, long f, long g, long h) { return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h; }
static int choix(int x)
{
    switch (x) {
    case 0: return 10;
    case 1:
    case 2: return 20;
    case -5: return 30;
    case 100: x++;
    case 101: return x;
    default: break;
    }
    return -1;
}
static int par_deux(int x) { return 2 * x; }
static int (*choisit(int i))(int) { return i ? par_deux : fact; }
int main(void)
{
    int i, s = 0;
    char c = 200; unsigned char uc = 200; short h = -2; unsigned short uh = 65535;
    unsigned u = 0; long l = 1L << 40; unsigned long ul = -1UL; _Bool b = 42;
    VERIFIE(c == -56 && uc == 200 && h == -2 && uh == 65535 && b == 1);
    u--; VERIFIE(u == UINT_MAX && u > 0 && u / 2 == 0x7fffffff && u + 2 == 1);
    VERIFIE(l == 1099511627776L && ul > l && ul / 3 == 6148914691236517205UL && ul % 10 == 5);
    VERIFIE(-7 / 2 == -3 && -7 % 2 == -1 && 7u / 2 == 3 && (-16 >> 2) == -4 && (0x80000000u >> 31) == 1);
    VERIFIE(INT_MIN < 0 && INT_MAX + 0u == 2147483647u && LONG_MAX > INT_MAX);
    VERIFIE((-1 < 0u) == 0 && (-1L < 0u) == 1 && sizeof(int) - 8 > 0);
    VERIFIE(sizeof(char) == 1 && sizeof(short) == 2 && sizeof l == 8 && sizeof(int[10]) == 40 && sizeof "abc" == 4 && _Alignof(long) == 8);
    VERIFIE((int8_t)0x180 == -128 && (uint16_t)0x12345 == 0x2345 && (int)0x1ffffffffL == -1);
    VERIFIE('A' + 1 == 'B' && "xyz"[1] == 'y' && '\n' == 10 && '\x41' == 'A' && '\101' == 'A' && 010 == 8 && 0x1F == 31);
    for (i = 0; i < 10; i++) { if (i == 3) continue; if (i == 8) break; s += i; }
    VERIFIE(s == 25 && i == 8);
    i = 0; do i++; while (i < 5); VERIFIE(i == 5);
    while (i) { i--; } VERIFIE(!i);
    for (int k = 0; k < 4; ++k) s += k; VERIFIE(s == 31);
    i = 5; VERIFIE(i++ == 5 && i == 6 && ++i == 7 && i-- == 7 && --i == 5);
    i += 10; i -= 3; i *= 4; i /= 3; i %= 7; VERIFIE(i == 2);
    i <<= 5; i |= 3; i &= ~1; i ^= 0xff; VERIFIE(i == 189);
    c = 100; c += 100; VERIFIE(c == -56);
    uc += 100; VERIFIE(uc == 44);
    b = 0; b += 5; VERIFIE(b == 1);
    u = 10; u -= 11; VERIFIE(u == UINT_MAX);
    VERIFIE((1 && 2) == 1 && (0 || 0) == 0 && !5 == 0 && (i > 0 ? "a" : "b")[0] == 'a');
    i = 0; VERIFIE((0 && ++i) == 0 && i == 0 && (1 || ++i) == 1 && i == 0);
    VERIFIE((i = 3, i + 1) == 4);
    VERIFIE(fact(10) == 3628800 && somme8(1, 1, 1, 1, 1, 1, 1, 1) == 36 && somme8(1, 2, 3, 4, 5, 6, 7, 8) == 204);
    VERIFIE(choix(0) == 10 && choix(1) == 20 && choix(2) == 20 && choix(-5) == 30 && choix(100) == 101 && choix(7) == -1);
    VERIFIE(choisit(1)(21) == 42 && choisit(0)(5) == 120 && (*choisit(1))(4) == 8);
    VERIFIE(1 + somme8(0, 0, 0, 0, 0, 0, fact(3), fact(fact(3))) == 1 + 42 + 8 * 720);
    i = 0;
retour:
    if (++i < 100) goto retour;
    VERIFIE(i == 100);
    return BILAN();
}
