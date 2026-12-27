/* Processeur PDP-11/45 en mode utilisateur, écrit de zéro.
   Un PDP-11 a huit registres de 16 bits (R6 = pile, R7 = compteur de programme),
   quatre drapeaux (N Z V C) et une mémoire de 64 Ko adressée à l'octet, petit-boutiste.
   Presque toute instruction désigne ses opérandes par un champ de 6 bits :
   3 bits de mode d'adressage + 3 bits de registre. */
#include "pdp11.h"
#include "processeur/lit_d.c"
#include "processeur/ecrit_d.c"
#include "processeur/operation_double.c"
#include "processeur/operation_simple.c"
#include "processeur/operation_etendue.c"
#include "processeur/cpu_pas.c"
