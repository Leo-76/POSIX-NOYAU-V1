/* structures par valeur, litteraux composes et larges, echanges avec la bibliotheque */
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include <arpa/inet.h>
#include "verifie.h"
struct un { char c[3]; };
struct deux { long a; int b; };
struct gros { long v[5]; };
struct p { int x, y; };
static struct un fait_un(char a) { struct un u = { { a, a + 1, 0 } }; return u; }
static struct deux fait_deux(long a, int b) { return (struct deux){ a, b }; }
static struct gros fait_gros(long k) { struct gros g; for (int i = 0; i < 5; i++) g.v[i] = k + i; return g; }
static long mange(struct un u, struct deux d, struct gros g, int z) { u.c[0] = 0; d.a++; g.v[0]++; return d.a + d.b + g.v[0] + g.v[4] + z + u.c[1]; }
static long debord(int a, int b, int c, int d, int e, struct deux s, int f, int g) { return a + b + c + d + e + s.a * 100 + s.b * 1000 + f * 10000 + g * 100000; }
static struct gros suite(struct gros g, ...) { va_list a; va_start(a, g); g.v[0] += va_arg(a, int); va_end(a); return g; }
static int norme(const struct p *p) { return p->x * p->x + p->y * p->y; }
static struct p *statique = &(struct p){ 3, 4 };
static int *liste = (int[]){ 5, 6, 7 };
int main(void)
{
    struct un u = fait_un('a'); VERIFIE(u.c[0] == 'a' && u.c[1] == 'b' && fait_un('x').c[1] == 'y');
    struct deux d = fait_deux(10, 20); VERIFIE(d.a == 10 && d.b == 20);
    struct gros g = fait_gros(100); VERIFIE(g.v[0] == 100 && g.v[4] == 104 && fait_gros(1).v[2] == 3);
    VERIFIE(mange(u, d, g, 1000) == 11 + 20 + 101 + 104 + 1000 + 'b');
    VERIFIE(u.c[0] == 'a' && d.a == 10 && g.v[0] == 100);
    VERIFIE(debord(1, 2, 3, 4, 5, d, 6, 7) == 15 + 1000 + 20000 + 60000 + 700000);
    long (*pm)(struct un, struct deux, struct gros, int) = mange; VERIFIE(pm(fait_un('a'), fait_deux(0, 0), fait_gros(0), 0) == 1 + 1 + 4 + 'b');
    VERIFIE(suite(g, 5).v[0] == 105);
    VERIFIE(norme(&(struct p){ 1, 2 }) == 5 && norme(statique) == 25 && liste[2] == 7 && (struct p){ .y = 8 }.y == 8 && (int){ 9 } == 9);
    wchar_t w[] = L"h\xe9", *q = L"ab" L"cd";
    VERIFIE(w[0] == L'h' && w[1] == 233 && sizeof w == 12);
    VERIFIE(wcslen(q) == 4 && q[3] == L'd' && L'é' == 233 && sizeof L"ab" == 12 && wcslen(L"é€") == 2);
    VERIFIE(strlen("012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789") == 300 && wcslen(L"012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789") == 300);
    /* structure passee a une fonction compilee par un autre compilateur */
    struct in_addr a; a.s_addr = htonl(0x7f000001); VERIFIE(!strcmp(inet_ntoa(a), "127.0.0.1"));
    div_t q2 = div(17, 5); VERIFIE(q2.quot == 3 && q2.rem == 2);
    lldiv_t q3 = lldiv(100, 7); VERIFIE(q3.quot == 14 && q3.rem == 2);
    return BILAN();
}
