/* tac [-b] [-s separateur] [fichier...] : les enregistrements de chaque fichier, du dernier au premier */
#include "libc.h"

static const char *sep = "\n";
static int avant;

static void renverse(FILE *f)
{
    size_t n = 0, cap = 4096, l = strlen(sep);
    char *t = malloc(cap);
    for (size_t lu; t && (lu = fread(t + n, 1, cap - n, f)) > 0; ) {
        n += lu;
        if (n == cap) t = realloc(t, cap *= 2);
    }
    if (!t) { dprintf(2, "tac: memoire insuffisante\n"); exit(1); }
    size_t fin = n;
    /* i parcourt les debuts possibles d'un separateur, de droite a gauche */
    for (long i = (long)n - (long)l; i >= 0; i--) {
        if (memcmp(t + i, sep, l)) continue;
        size_t coupe = avant ? (size_t)i : (size_t)i + l;
        if (coupe < fin) { fwrite(t + coupe, 1, fin - coupe, stdout); fin = coupe; }
        i -= (long)l - 1;
    }
    fwrite(t, 1, fin, stdout);
    free(t);
}

int main(int ac, char **av)
{
    int i = 1, erreur = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-b")) avant = 1;
        else if (!strcmp(av[i], "-s") && i + 1 < ac && av[i + 1][0]) sep = av[++i];
        else { dprintf(2, "usage: tac [-b] [-s separateur] [fichier...]\n"); return 1; }
    }
    if (i == ac) renverse(stdin);
    for (; i < ac; i++) {
        FILE *f = strcmp(av[i], "-") ? fopen(av[i], "r") : stdin;
        if (!f) { perror(av[i]); erreur = 1; continue; }
        renverse(f);
        if (f != stdin) fclose(f);
    }
    return fflush(stdout) ? 1 : erreur;
}
