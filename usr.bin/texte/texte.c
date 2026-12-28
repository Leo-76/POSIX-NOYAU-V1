/* spell, tbl, eqn, troff et refer : un seul programme, choisi par son nom */
#include "texte.h"

void *plus(void *p, size_t n)
{
    p = realloc(p, n ? n : 1);
    if (!p) { dprintf(2, "texte: memoire insuffisante\n"); exit(1); }
    return p;
}
int sur_entrees(int ac, char **av, int premier, void (*f)(char *))
{
    char *l = NULL;
    size_t n = 0;
    int rendu = 0, i = premier;
    do {
        FILE *e = i >= ac || !strcmp(av[i], "-") ? stdin : fopen(av[i], "r");
        if (!e) { perror(av[i]); rendu = 1; continue; }
        for (ssize_t k; (k = getline(&l, &n, e)) >= 0; ) {
            if (k && l[k - 1] == '\n') l[k - 1] = 0;
            f(l);
        }
        if (e != stdin) fclose(e);
    } while (++i < ac);
    free(l);
    return rendu;
}
int main(int ac, char **av)
{
    static const struct { const char *nom; int (*f)(int, char **); } t[] = {
        { "spell", cmd_spell }, { "tbl", cmd_tbl }, { "eqn", cmd_eqn }, { "troff", cmd_troff }, { "refer", cmd_refer } };
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "texte") && ac > 1) nom = *++av, ac--;
    for (size_t i = 0; i < sizeof t / sizeof *t; i++)
        if (!strcmp(nom, t[i].nom)) return t[i].f(ac, av);
    dprintf(2, "usage: texte spell|tbl|eqn|troff|refer [argument ...]\n");
    return 2;
}
