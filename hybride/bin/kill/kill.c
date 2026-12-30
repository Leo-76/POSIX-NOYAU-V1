/* kill : Envoie un signal (15 par defaut). */
#include "u.h"

int main(int ac, char **av)
{
    int sig = 15, i = 1;
    if (ac > 1 && av[1][0] == '-') sig = atoi(av[i++] + 1);
    if (i >= ac || tue(atoi(av[i]), sig)) { fdprintf(2, "kill: echec\n"); return 1; }
    return 0;
}
