/* un octet, en attendant au plus ms millisecondes (-1 : sans limite) */
static int octet(int ms)
{
    if (ms >= 0) {
        struct pollfd p = { E->e, POLLIN, 0 };
        if (poll(&p, 1, ms) <= 0) return ERR;
    }
    unsigned char c;
    return read(E->e, &c, 1) == 1 ? c : ERR;
}
#include "../curses_touches.h"
int ungetch(int c) { if (E->n_attente >= 64) return ERR; E->attente[E->n_attente++] = c; return OK; }
