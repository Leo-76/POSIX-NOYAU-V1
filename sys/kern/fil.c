/* Fils d'execution et futex : le noyau cree, endort et reveille ; pthread.h est ecrit par-dessus */
#include "k.h"
#include "fil/msr_fs.c"
#include "fil/robuste_libere.c"
#include "fil/fil_appel.c"
