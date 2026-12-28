#include "v7outils.h"

static const struct { const char *nom; int (*f)(int, char **); } table[] = {
#define E(n) { #n, cmd_##n }
    E(banner), E(rev), E(col), E(cb), E(look), E(lorder), E(ptx), E(deroff), E(roff), { "nroff", cmd_roff },
    E(factor), E(primes), E(sum), E(size), E(units), E(dc), E(wall), E(write), E(who), E(mail), E(quot),
    E(calendar), E(cc), E(egrep), E(fgrep), E(tar), E(crypt), E(diff3), E(graph), E(plot), E(spline), E(typo), E(bas)
};

int sur_fichiers(int ac, char **av, int premier, void (*f)(FILE *))
{
    if (premier >= ac) { f(stdin); return 0; }
    int rendu = 0;
    for (int i = premier; i < ac; i++) {
        FILE *e = !strcmp(av[i], "-") ? stdin : fopen(av[i], "r");
        if (!e) { perror(av[i]); rendu = 1; continue; }
        f(e);
        if (e != stdin) fclose(e);
    }
    return rendu;
}
char *ligne(FILE *f, char **t, size_t *n)
{
    ssize_t k = getline(t, n, f);
    if (k < 0) return NULL;
    if (k && (*t)[k - 1] == '\n') (*t)[k - 1] = 0;
    return *t;
}
void *plus(void *p, size_t n)
{
    p = realloc(p, n ? n : 1);
    if (!p) { dprintf(2, "outils7: plus de memoire\n"); exit(1); }
    return p;
}

int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "outils7") && ac > 1) nom = *++av, ac--;
    for (size_t i = 0; i < sizeof table / sizeof *table; i++)
        if (!strcmp(nom, table[i].nom)) {
            int r = table[i].f(ac, av);
            fflush(stdout);
            return r;
        }
    dprintf(2, "usage: outils7 commande [argument...]\n");
    return 2;
}
