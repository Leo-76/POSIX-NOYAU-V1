/* rm : Supprime un fichier. */
#include "u.h"

int main(int ac, char **av) { return ac < 2 || unlink(av[1]) ? (fdprintf(2, "rm: echec\n"), 1) : 0; }
