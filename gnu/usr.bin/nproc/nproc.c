/* nproc : nombre de processeurs utilisables */
#include "libc.h"

int main(int ac, char **av)
{
    if (ac > 1 && strcmp(av[1], "--all")) { dprintf(2, "usage: nproc [--all]\n"); return 1; }
    puts("1");                          /* le noyau n'ordonnance que sur un processeur */
    return 0;
}
