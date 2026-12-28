/* Jeux sur le terminal texte. Chacun lit des lignes et s'arrete a la fin de l'entree.
   La variable GRAINE fixe le hasard. */
#include <libc.h>

#define JEU(n) int jeu_##n(int ac, char **av)
JEU(arithmetic); JEU(moo); JEU(hangman); JEU(anagram); JEU(bj); JEU(quiz); JEU(fortune);
JEU(maze); JEU(bcd); JEU(ppt); JEU(fish); JEU(grotte);
JEU(ttt); JEU(cubic); JEU(reversi); JEU(checkers); JEU(backgammon); JEU(chess);

/* lit une ligne en minuscules, sans blancs autour ; 0 : fin de l'entree ou "fin" */
int demande(const char *invite, char *t, int taille);
int alea(int n);                                   /* de 0 a n-1 */
