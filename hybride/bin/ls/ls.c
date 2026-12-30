/* ls : Liste un repertoire trie par nom, avec les tailles ; 128 entrees au plus. */
#include "u.h"

static int par_nom(const void *a, const void *b) { return strcmp(((const struct entree_sys *)a)->nom, ((const struct entree_sys *)b)->nom); }
int main(int ac, char **av)
{
    static struct entree_sys e[128];
    const char *rep = ac > 1 ? av[1] : ".";
    int d = ouvre(rep, O_LECT), n = 0;
    if (d < 0) { fdprintf(2, "ls: %s : inconnu\n", rep); return 1; }
    while (n < 128 && !entree(d, n, &e[n])) n++;
    ferme(d);
    qsort(e, (size_t)n, sizeof *e, par_nom);
    for (int i = 0; i < n; i++) printf("%7ld  %s%s\n", e[i].taille, e[i].nom, e[i].rep ? "/" : "");
    return 0;
}
