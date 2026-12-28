/* format d'un catalogue de messages, propre a ce systeme : marque, nombre d'entrees, table triee
   par jeu puis numero, puis les textes termines par un zero ; decalages depuis le debut */
#ifndef CATALOGUE_H
#define CATALOGUE_H
#define CAT_MARQUE 0x31544143u          /* "CAT1" */
struct cat_entree { unsigned jeu, numero, decalage; };
#endif
