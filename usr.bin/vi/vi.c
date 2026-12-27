/* vi et ex : un editeur ecrit pour ce systeme. Le tampon est un tableau de lignes ; vi s'affiche avec curses.
   "." rejoue les touches de la derniere modification. */
#include <libc.h>
#include <curses.h>
#include <regex.h>
#include <setjmp.h>
#include <fcntl.h>
#include "parties/affiche.c"
#include "parties/adresse.c"
#include "parties/substitue.c"
#include "parties/regle.c"
#include "parties/execute_ex.c"
#include "parties/lit_ligne_ex.c"
#include "parties/insertion.c"
#include "parties/cherche.c"
#include "parties/mouvement.c"
#include "parties/operateur.c"
#include "parties/commande.c"
#include "parties/main.c"
