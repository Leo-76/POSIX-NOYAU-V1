/* Shell dans l'esprit du "Shell Command Language" POSIX : listes, tubes, redirections et documents
   en ligne, if / while / until / for / case, groupes, sous-shells, fonctions, $(...), $((...)),
   ${v:-m}, jokers, controle des travaux, edition de ligne avec historique et completion. */
#include <libc.h>
#include <sys/resource.h>
#include "parties/lit_jeton.c"
#include "parties/composee.c"
#include "parties/commande.c"
#include "parties/arith_primaire.c"
#include "parties/arith_expr.c"
#include "parties/dollar.c"
#include "parties/developpe.c"
#include "parties/ajoute_champ.c"
#include "parties/redirige.c"
#include "parties/test_primaire.c"
#include "parties/lit_interne.c"
#include "parties/lit_options.c"
#include "parties/chemin.c"
#include "parties/interne.c"
#include "parties/commande_simple.c"
#include "parties/lance.c"
#include "parties/execute.c"
#include "parties/complete.c"
#include "parties/recherche.c"
#include "parties/edite.c"
#include "parties/lit_ligne.c"
#include "parties/main.c"
