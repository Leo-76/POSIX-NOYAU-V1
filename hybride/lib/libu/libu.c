/* Bibliotheque des programmes : appels systeme et printf. Les chaines, qsort, etc. viennent
 * de import/px (FUNCTION-POSIX-24). */
#include "u.h"
#include <format.h>
int errno;
long appel(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "memory");
    return r;
}
struct sortie { int fd, n; char d[256]; };
static void met(void *ctx, char c)
{
    struct sortie *s = ctx;
    s->d[s->n++] = c;
    if (s->n == sizeof s->d) { ecrit(s->fd, s->d, s->n); s->n = 0; }
}
static void vers(int fd, const char *f, va_list ap)
{
    struct sortie s; s.fd = fd; s.n = 0;
    formate(met, &s, f, ap);
    if (s.n) ecrit(fd, s.d, s.n);
}
void printf(const char *f, ...) { va_list ap; va_start(ap, f); vers(1, f, ap); va_end(ap); }
void fdprintf(int fd, const char *f, ...) { va_list ap; va_start(ap, f); vers(fd, f, ap); va_end(ap); }

/* descripteur vers la sortie standard, jusqu'a la fin */
int copie(int d)
{
    char t[1024];
    long n;
    while ((n = lit(d, t, sizeof t)) > 0) if (ecrit(1, t, n) != n) return 1;
    return n < 0;
}

/* "A.B.C.D" en nombre ; 0 si mal forme */
uint32_t adresse(const char *s)
{
    uint32_t a = 0;
    for (int i = 0; i < 4; i++) {
        char *fin;
        long x = strtol(s, &fin, 10);
        if (fin == s || x < 0 || x > 255 || (i < 3 && *fin != '.')) return 0;
        a = a << 8 | (uint32_t)x;
        s = fin + 1;
    }
    return a;
}
