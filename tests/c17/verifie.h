#include <stdio.h>
static int essais, echecs;
#define VERIFIE(c) do { essais++; if (!(c)) { echecs++; printf("ECHEC %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
#define BILAN() (printf("%s : %d/%d\n", __FILE__, essais - echecs, essais), echecs != 0)
