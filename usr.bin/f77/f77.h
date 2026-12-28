/* f77 et ratfor */
#include <libc.h>

int cmd_ratfor(int ac, char **av);
/* traduit un source Ratfor en Fortran ; 0 si tout va bien */
int ratfor_traduit(FILE *entree, FILE *sortie, const char *nom);
/* ajoute les unites d'un fichier Fortran a l'assembleur ; rend le nombre d'erreurs */
int f77_compile(FILE *entree, const char *nom);
/* ecrit les blocs common et le nombre total d'erreurs */
int f77_termine(void);
extern FILE *asmf;
void *plus(void *p, size_t n);
