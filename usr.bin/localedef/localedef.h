/* localedef : lecture d'une definition de locale POSIX et ecriture de la forme compilee (<loc_bin.h>) */
#include <libc.h>
#include <posix.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <loc_bin.h>

#define MAXCAR 4096
#define MAXSYM 4096
extern struct loc_car cars[MAXCAR];
extern unsigned ncars, niveaux, indefini;
extern char chaines[32768];
extern size_t nchaines;
extern int avertissements, utf8;
extern char echappement, commentaire;

_Noreturn void fatal(const char *fmt, const char *arg);
void avertit(const char *fmt, const char *arg);
struct loc_car *caractere(unsigned code);
void mot_ajoute(const char *mot, const char *valeur);
/* lecture : une ligne logique de la source, ou NULL */
char *ligne_source(void);
void ligne_rend(const char *);
/* un symbole, un caractere ou un echappement ; *code recoit son code ; rend la suite, NULL si inconnu */
const char *element(const char *p, long *code);
void categorie(const char *nom);
void categorie_posix(const char *nom);
