/* ping : Envoie trois demandes d'echo. */
#include "u.h"

int main(int ac, char **av)
{
    uint32_t a = ac > 1 ? adresse(av[1]) : 0;
    if (!a) { fdprintf(2, "usage: ping A.B.C.D\n"); return 2; }
    int recus = 0;
    for (int i = 0; i < 3; i++) {
        long t = ping(a, i);
        if (t >= 0) recus++, printf("reponse %d de %s en %ld ms\n", i, av[1], t * 10);
    }
    printf("%d/3 recus\n", recus);
    return !recus;
}
