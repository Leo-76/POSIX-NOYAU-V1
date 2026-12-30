/* echo : Ecrit les mots separes par des espaces. */
#include "u.h"

int main(int ac, char **av)
{
    for (int i = 1; i < ac; i++) printf("%s%s", i > 1 ? " " : "", av[i]);
    printf("\n");
    return 0;
}
