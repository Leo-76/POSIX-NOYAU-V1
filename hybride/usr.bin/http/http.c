/* http : Demande une page en HTTP/1.0 et l'ecrit. */
#include "u.h"

int main(int ac, char **av)
{
    uint32_t a = ac > 1 ? adresse(av[1]) : 0;
    if (!a) { fdprintf(2, "usage: http A.B.C.D [port] [chemin]\n"); return 2; }
    int d = tcp(a, ac > 2 ? atoi(av[2]) : 80);
    if (d < 0) { fdprintf(2, "http: connexion refusee\n"); return 1; }
    fdprintf(d, "GET %s HTTP/1.0\r\n\r\n", ac > 3 ? av[3] : "/");
    copie(d);
    ferme(d);
    return 0;
}
