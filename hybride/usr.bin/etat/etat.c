/* etat : Affiche les compteurs du noyau : memoire et disque. */
#include "u.h"

int main(int ac, char **av)
{
    (void)ac; (void)av;
    struct stats_sys s;
    stats(&s);
    printf("pages libres %lu, fautes %lu, copies %lu, evictions %lu, retours %lu\n",
           s.pages_libres, s.fautes, s.copies, s.evictions, s.retours);
    printf("disque : %lu blocs lus, %lu ecrits ; %lu tics\n", s.disque_lus, s.disque_ecrits, s.tics);
    return 0;
}
