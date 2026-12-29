/* rfork, close_range, closefrom, issetugid (<sys/unistd.h>) */
#include <sys/unistd.h>
int rfork(int drapeaux)
{
    /* sans RFPROC : pas de nouveau processus, rien a preparer */
    if (!(drapeaux & RFPROC)) return (int)S1(rfork, drapeaux);
    __crochets_fork(0);
    int r = (int)S1(rfork, drapeaux);
    if (!r) { __verrous_apres_fork(); __fils_apres_fork(); if (__aio_apres_fork) __aio_apres_fork(); }
    __crochets_fork(r ? 1 : 2);
    return r;
}
int close_range(unsigned int bas, unsigned int haut, int drapeaux) { return (int)S3(close_range, bas, haut, drapeaux); }
void closefrom(int bas) { S3(close_range, bas < 0 ? 0 : bas, ~0u, 0); }
int issetugid(void) { return (int)S1(issetugid, 0); }
