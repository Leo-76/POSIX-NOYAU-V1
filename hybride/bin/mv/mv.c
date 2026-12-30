/* mv : Renomme, sans changer de systeme de fichiers. */
#include "u.h"

int main(int ac, char **av)
{
    if (ac != 3) { fdprintf(2, "usage: mv source destination\n"); return 2; }
    char t[96];
    const char *vers = av[2], *s = strrchr(av[1], '/');
    struct entree_sys e[1];
    int d = ouvre(vers, O_LECT);
    if (d >= 0) {                                   /* vers un repertoire : le nom est garde */
        ferme(d);
        if (!stat_(vers, e) && e->rep) {
            size_t l = strlcpy(t, vers, sizeof t);
            if (l + 1 < sizeof t) { t[l] = '/'; strlcpy(t + l + 1, s ? s + 1 : av[1], sizeof t - l - 1); vers = t; }
        }
    }
    if (renomme(av[1], vers)) { fdprintf(2, "mv: echec\n"); return 1; }
    return 0;
}
