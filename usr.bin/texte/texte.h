#include <libc.h>
int cmd_spell(int, char **);
int cmd_tbl(int, char **);
int cmd_eqn(int, char **);
int cmd_troff(int, char **);
int cmd_refer(int, char **);
/* les lignes des fichiers nommes, ou de l'entree ; rend 1 si l'un manque */
int sur_entrees(int ac, char **av, int premier, void (*f)(char *));
void *plus(void *p, size_t n);
