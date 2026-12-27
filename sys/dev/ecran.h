/* Ecran : la console ecrit des cellules de 80 x 25 (octet bas : caractere CP437, haut : couleurs).
   En mode texte VGA ce sont celles de la carte ; en mode graphique (UEFI) une copie en memoire,
   dessinee point par point dans le tampon d'image. */
#ifndef ECRAN_H
#define ECRAN_H
#include "k.h"

#define ECRAN_COLS 80
#define ECRAN_LIGNES 25

extern volatile u16 *ecran_texte;
/* tampon d'image lineaire donne par le chargeur ; sans appel, l'ecran reste en mode texte */
void ecran_graphique(u64 adresse, u32 pas, u32 largeur, u32 hauteur, u32 bits);
void ecran_curseur(int x, int y);
void ecran_rafraichit(void);        /* sans effet en mode texte */
#endif
