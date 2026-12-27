/* paquet [-r racine] creer|installer|lister|retirer ... */
#include "paquet.h"

int main(int ac, char **av)
{
    const char *racine = "/"; int i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-r")) { racine = av[i + 1]; i += 2; }
    const char *a = i < ac ? av[i++] : "";
    int n = ac - i;
    if (!strcmp(a, "creer") && n == 3) return cree(av[i], av[i + 1], av[i + 2]);
    if (!strcmp(a, "installer") && n == 1) return installe(racine, av[i]);
    if (!strcmp(a, "lister") && n <= 1) return liste(racine, n ? av[i] : NULL);
    if (!strcmp(a, "retirer") && n == 1) return retire(racine, av[i]);
    dprintf(2, "usage: paquet creer nom dossier archive\n       paquet [-r racine] installer archive | lister [nom] | retirer nom\n");
    return 2;
}
