/* fichiers de reglages "cle = valeur" avec sections "[nom]" (lib/libini) */
#ifndef INI_H
#define INI_H
#include <stdio.h>

#define INI_LIGNE 1024          /* plus longue ligne acceptee */

/* appelle f pour chaque reglage (section "" avant la premiere) ; les lignes qui commencent par # ou ;
   sont des commentaires. S'arrete si f rend non nul et rend cette valeur ; rend le numero negatif de
   la premiere ligne incorrecte ; 0 sinon */
int ini_lit(FILE *, int (*f)(const char *section, const char *cle, const char *valeur, void *), void *);
/* la derniere valeur de section/cle dans le fichier ; 0 si trouvee, 1 si absente, -1 si illisible */
int ini_cherche(const char *chemin, const char *section, const char *cle, char *valeur, size_t taille);
#endif
