/* fsync fichier... : demande l'ecriture sur le disque des fichiers nommes */
#include "libc.h"

int main(int ac, char **av)
{
    int code = 0;
    if (ac < 2) { dprintf(2, "usage: fsync fichier...\n"); return 1; }
    for (int i = 1; i < ac; i++) {
        int f = open(av[i], O_RDONLY);
        if (f < 0 || fsync(f)) { perror(av[i]); code = 1; }
        if (f >= 0) close(f);
    }
    return code;
}
