/* lsmp [-p pid] : les ports et les semaphores Mach */
#include "libc.h"
#include <mach/port_info.h>

int main(int ac, char **av)
{
    long pid = 0;
    if (ac == 3 && !strcmp(av[1], "-p")) {
        char *fin;
        pid = strtol(av[2], &fin, 10);
        if (*fin || pid <= 0) ac = 2;
    } else if (ac != 1) ac = 2;
    if (ac == 2) { dprintf(2, "usage: lsmp [-p pid]\n"); return 1; }
    struct mach_objet o;
    printf("%-10s %6s %10s %6s %8s %s\n", "genre", "pid", "nom", "valeur", "attentes", "annuaire");
    for (int i = 0; mach_port_space_next(&i, &o) == KERN_SUCCESS; )
        if (!pid || o.pid == pid)
            printf("%-10s %6d %10u %6d %8d %s\n", o.genre == OBJET_PORT ? "port" : "semaphore",
                   o.pid, o.nom, o.valeur, o.attentes, o.inscrit[0] ? o.inscrit : "-");
    return fflush(stdout) != 0;
}
