/* manque dans les en-tetes de V1 ; ajoute pour la seule cible contrib */
#include_next <sys/stat.h>
#include <sys/types.h>
#ifndef S_IRWXU
#define S_IRWXU 0700
#endif
#ifndef S_IRWXG
#define S_IRWXG 0070
#endif
#ifndef S_IRWXO
#define S_IRWXO 0007
#endif
