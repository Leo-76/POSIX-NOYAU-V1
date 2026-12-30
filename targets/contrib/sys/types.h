/* manque dans les en-tetes de V1 ; ajoute pour la seule cible contrib */
#include_next <sys/types.h>
#ifndef CONTRIB_DEV_T
#define CONTRIB_DEV_T
typedef unsigned long dev_t;            /* struct stat : st_dev sur 64 bits */
#endif
