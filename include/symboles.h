/* la table des symboles d'un executable ELF64, pour adb et prof */
#ifndef SYMBOLES_H
#define SYMBOLES_H
#include "libc.h"

struct symbole { unsigned long adresse; const char *nom; int fonction; };
struct programme { unsigned char *d; size_t n; struct symbole *s; long ns; };

static int par_adresse(const void *a, const void *b)
{
    unsigned long x = ((const struct symbole *)a)->adresse, y = ((const struct symbole *)b)->adresse;
    return x < y ? -1 : x > y;
}
/* 0 si le fichier est un ELF64 lisible ; les symboles sont tries par adresse */
static int programme_lit(const char *nom, struct programme *p)
{
    struct eh { unsigned char ident[16]; unsigned short type, machine; unsigned version; unsigned long entry, phoff, shoff; unsigned flags;
        unsigned short ehsize, phentsize, phnum, shentsize, shnum, shstrndx; } *e;
    struct sh { unsigned name, type; unsigned long flags, addr, offset, size; unsigned link, info; unsigned long align, entsize; } *s;
    struct sy { unsigned name; unsigned char info, other; unsigned short shndx; unsigned long value, size; } *y;
    struct stat st;
    int fd = open(nom, O_RDONLY);
    memset(p, 0, sizeof *p);
    if (fd < 0 || fstat(fd, &st) || !(p->d = malloc(st.st_size + 1))) return -1;
    while (p->n < (size_t)st.st_size) {
        ssize_t k = read(fd, p->d + p->n, st.st_size - p->n);
        if (k <= 0) break;
        p->n += k;
    }
    close(fd);
    e = (void *)p->d;
    if (p->n < sizeof *e || memcmp(e->ident, "\177ELF\2\1", 6)) return -1;
    if (!e->shnum || e->shoff > p->n || (p->n - e->shoff) / sizeof *s < e->shnum) return 0;
    s = (void *)(p->d + e->shoff);
    for (int i = 0; i < e->shnum; i++) {
        if (s[i].type != 2 || s[i].link >= e->shnum || s[i].offset > p->n || s[i].size > p->n - s[i].offset) continue;
        const struct sh *t = &s[s[i].link];
        if (t->offset > p->n || t->size > p->n - t->offset || !t->size || p->d[t->offset + t->size - 1]) continue;
        y = (void *)(p->d + s[i].offset);
        long n = s[i].size / sizeof *y;
        p->s = malloc((n ? n : 1) * sizeof *p->s);
        for (long k = 1; k < n && p->s; k++) {
            if (!y[k].name || y[k].name >= t->size || !y[k].shndx) continue;
            p->s[p->ns].adresse = y[k].value;
            p->s[p->ns].nom = (const char *)p->d + t->offset + y[k].name;
            p->s[p->ns++].fonction = (y[k].info & 15) == 2;
        }
        break;
    }
    if (p->ns) qsort(p->s, p->ns, sizeof *p->s, par_adresse);
    return 0;
}
/* le dernier symbole a une adresse <= a, ou -1 */
static long programme_cherche(const struct programme *p, unsigned long a)
{
    long bas = 0, haut = p->ns;
    while (bas < haut) { long m = (bas + haut) / 2; if (p->s[m].adresse <= a) bas = m + 1; else haut = m; }
    return bas - 1;
}
#endif
