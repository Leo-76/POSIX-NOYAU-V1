/* deflate (RFC 1951) : compression et decompression d'un flux. Le programme fournit les deux
   fonctions d'entree et de sortie ; rien d'autre n'est demande a la bibliotheque. */
#ifndef DEFLATE_H
#define DEFLATE_H
long gz_entree(unsigned char *, long);          /* octets lus, 0 a la fin, -1 en cas d'erreur */
int gz_sortie(const unsigned char *, long);     /* 0, ou -1 en cas d'erreur */

/* niveau 1 (rapide) a 9 (serre) ; 0 reussi */
int deflate_flux(int niveau);
/* lit un flux deflate octet par octet, sans depasser sa fin. 0 reussi, -1 donnees
   incorrectes ou tronquees, -2 erreur d'ecriture */
int inflate_flux(int (*octet)(void));
#endif
