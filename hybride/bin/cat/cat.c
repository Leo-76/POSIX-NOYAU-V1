/* cat : Ecrit les fichiers, ou l'entree standard, sur la sortie standard. */
#include "u.h"

int main(int ac, char **av)
{
    if (ac < 2) return copie(0);
    for (int i = 1; i < ac; i++) {
        int d = ouvre(av[i], O_LECT);
        if (d < 0 || copie(d)) { fdprintf(2, "cat: %s : illisible\n", av[i]); return 1; }
        ferme(d);
    }
    return 0;
}
