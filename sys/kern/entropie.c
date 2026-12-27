/* Alea de repli pour les processeurs sans RDRAND : les instants des interruptions du clavier et de la
   liaison serie, et des operations du disque (compteur TSC, horloge), melanges par SHA-256.
   PLUS FAIBLE qu'un generateur materiel, non audite, sans estimation de l'entropie reelle : sous un
   emulateur, ou si l'entree vient d'une machine, les instants peuvent etre previsibles. */
#include "k.h"
#include "entropie/etat.c"
#include "entropie/entropie_evenement.c"
#include "entropie/entropie_lit.c"
