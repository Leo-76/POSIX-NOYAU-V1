/* strip : retire ce qui ne sert ni a l'execution ni a l'edition des liens */
#include <libc.h>
#include <posix.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "../elf64.h"

/* rend le nouvel objet, ou NULL si le format n'est pas reconnu */
static unsigned char *allege(const unsigned char *d, size_t n, size_t *taille)
{
    if (!elf_valide(d, n)) return NULL;
    const Ehdr *e = (const void *)d;
    if (e->type == 2 || e->type == 3) {             /* executable : les segments suffisent */
        if (e->phoff > n || (n - e->phoff) / sizeof(Phdr) < e->phnum) return NULL;
        const Phdr *p = (const void *)(d + e->phoff);
        size_t fin = e->phoff + e->phnum * sizeof *p;
        for (int i = 0; i < e->phnum; i++) if (p[i].filesz && p[i].offset + p[i].filesz > fin) fin = p[i].offset + p[i].filesz;
        if (fin > n) return NULL;
        unsigned char *r = ar_memoire(NULL, fin);
        memcpy(r, d, fin);
        Ehdr *h = (void *)r;
        h->shoff = 0; h->shnum = h->shstrndx = 0;
        *taille = fin;
        return r;
    }
    if (e->type != 1 || !e->shnum || e->shstrndx >= e->shnum) return NULL;
    const Shdr *sh = (const void *)(d + e->shoff);
    const char *noms = (const char *)d + sh[e->shstrndx].offset;
    int ns = e->shnum, *rang = ar_memoire(NULL, ns * sizeof *rang), nn = 0, symtab = -1;
    for (int i = 0; i < ns; i++) {
        const char *x = noms + sh[i].name;
        int cible = sh[i].type == 4 && sh[i].info < (unsigned)ns ? (int)sh[i].info : i;
        const char *y = noms + sh[cible].name;
        int inutile = i && (!strncmp(x, ".debug", 6) || !strncmp(y, ".debug", 6) || !strcmp(x, ".comment"));
        rang[i] = inutile ? -1 : nn++;
        if (sh[i].type == 2) symtab = i;
    }
    /* les symboles : les globaux, et les locaux que cite une relocation */
    unsigned long nsym = symtab < 0 ? 0 : sh[symtab].size / sizeof(Esym), ng = 1, locaux = 1;
    const Esym *sym = symtab < 0 ? NULL : (const void *)(d + sh[symtab].offset);
    unsigned long *nouveau = ar_memoire(NULL, (nsym + 1) * sizeof *nouveau);
    char *cite = ar_memoire(NULL, nsym + 1);
    memset(cite, 0, nsym + 1);
    for (int i = 0; i < ns; i++) {
        if (sh[i].type != 4 || rang[i] < 0) continue;
        const Rela *r = (const void *)(d + sh[i].offset);
        for (unsigned long k = 0; k < sh[i].size / sizeof *r; k++) if (r[k].info >> 32 < nsym) cite[r[k].info >> 32] = 1;
    }
    Sortie table = { 0 }, chaines = { 0 };
    Esym vide = { 0 };
    sortie(&table, &vide, sizeof vide); sortie(&chaines, "", 1);
    for (unsigned long k = 1; k < nsym; k++) {
        if (!(sym[k].info >> 4) && !cite[k]) { nouveau[k] = 0; continue; }
        Esym x = sym[k];
        const char *nom = (const char *)d + sh[sh[symtab].link].offset + x.name;
        x.name = *nom ? chaines.n : 0;
        if (*nom) sortie(&chaines, nom, strlen(nom) + 1);
        if (x.shndx && x.shndx < ns) x.shndx = rang[x.shndx] < 0 ? 0 : rang[x.shndx];
        sortie(&table, &x, sizeof x);
        nouveau[k] = ng++;
        if (!(x.info >> 4)) locaux = ng;
    }
    Sortie o = { 0 };
    Shdr *neuf = ar_memoire(NULL, nn * sizeof *neuf);
    sortie(&o, d, sizeof *e);
    for (int i = 0; i < ns; i++) {
        if (rang[i] < 0) continue;
        Shdr h = sh[i];
        while (o.n % 16) sortie(&o, "", 1);
        const unsigned char *contenu = d + h.offset;
        unsigned char *r = NULL;
        if (i == symtab) { contenu = table.p; h.size = table.n; h.info = locaux; }
        else if (symtab >= 0 && i == (int)sh[symtab].link && i != e->shstrndx) { contenu = chaines.p; h.size = chaines.n; }
        else if (h.type == 4) {
            r = ar_memoire(NULL, h.size);
            memcpy(r, contenu, h.size);
            Rela *x = (void *)r;
            for (unsigned long k = 0; k < h.size / sizeof *x; k++) if (x[k].info >> 32 < nsym) x[k].info = nouveau[x[k].info >> 32] << 32 | (x[k].info & 0xffffffff);
            contenu = r;
        }
        if (h.link < (unsigned)ns && rang[h.link] >= 0) h.link = rang[h.link];
        if (h.type == 4 && h.info < (unsigned)ns) h.info = rang[h.info];
        h.offset = i ? o.n : 0;
        if (i && h.type != 8) sortie(&o, contenu, h.size);
        neuf[rang[i]] = h;
        free(r);
    }
    while (o.n % 16) sortie(&o, "", 1);
    Ehdr h = *e;
    h.shoff = o.n; h.shnum = nn; h.shstrndx = rang[e->shstrndx];
    sortie(&o, neuf, nn * sizeof *neuf);
    memcpy(o.p, &h, sizeof h);
    free(neuf); free(table.p); free(chaines.p); free(rang); free(nouveau); free(cite);
    *taille = o.n;
    return o.p;
}
int main(int ac, char **av)
{
    int i = 1, statut = 0;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) { fputs("usage: strip fichier ...\n", stderr); return 2; }
    for (; i < ac; i++) {
        size_t n, m = 0;
        struct stat st;
        unsigned char *d = stat(av[i], &st) ? NULL : lit_tout(av[i], &n), *r = NULL;
        if (!d) { fprintf(stderr, "strip: %s : illisible\n", av[i]); statut = 1; continue; }
        Archive a = { 0 };
        int genre = ar_decode(d, n, &a);
        if (genre > 0) {
            for (int k = 0; k < a.n; k++) {
                size_t t;
                unsigned char *x = allege(a.m[k].d, a.m[k].taille, &t);
                if (x) a.m[k].d = x, a.m[k].taille = t;          /* les autres membres restent tels quels */
            }
            Sortie o = { 0 };
            ar_code(&a, &o);
            r = o.p; m = o.n;
        } else if (!genre) r = allege(d, n, &m);
        if (!r) { fprintf(stderr, "strip: %s : format non reconnu\n", av[i]); statut = 1; continue; }
        if (ecrit_tout(av[i], r, m, st.st_mode & 07777)) { perror(av[i]); statut = 1; }
    }
    return statut;
}
