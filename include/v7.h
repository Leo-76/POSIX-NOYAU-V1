/* Fonctions de l'epoque d'UNIX V7 qui manquaient a la libc (lib/libv7) */
#ifndef V7_H
#define V7_H
#include "libc.h"

/* mot de passe par DES : sel de deux caracteres, resultat de treize. Faible, garde pour l'histoire. */
char *crypt(const char *cle, const char *sel);
void setkey(const char bits[64]);
void encrypt(char bits[64], int dechiffre);

/* conversions : chiffres sans point, position du point et signe a part */
char *ecvt(double, int chiffres, int *point, int *negatif);
char *fcvt(double, int decimales, int *point, int *negatif);
char *gcvt(double, int chiffres, char *);

int getw(FILE *);
int putw(int, FILE *);
char *getpass(const char *invite);
int getpw(int uid, char *ligne);
void l3tol(long *, const char *, int);
void ltol3(char *, const long *, int);
char *mktemp(char *modele);
char *index(const char *, int);
char *rindex(const char *, int);
int stime(const time_t *);
struct timeb { time_t time; unsigned short millitm; short timezone, dstflag; };
int ftime(struct timeb *);
int ttyslot(void);
#define isascii(c) ((unsigned)(c) < 128)
#endif
