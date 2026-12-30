/* mkdir : Cree un repertoire. */
#include "u.h"

int main(int ac, char **av) { return ac < 2 || mkdir(av[1]) ? (fdprintf(2, "mkdir: echec\n"), 1) : 0; }
