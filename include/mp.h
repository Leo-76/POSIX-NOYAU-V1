/* Entiers de taille quelconque (lib/libv7). La puissance modulaire s'appelle mpow : pow est a libm. */
#ifndef MP_H
#define MP_H
#include "libc.h"

typedef struct { int len; unsigned short *val; int signe; } MINT;   /* base 10000, poids faible d'abord */

MINT *itom(long);
MINT *stom(const char *);                        /* chiffres decimaux, signe '-' admis ; NULL sinon */
char *mtos(const MINT *);                        /* chaine a liberer par free */
void mfree(MINT *);
void mcopie(const MINT *, MINT *);
void madd(const MINT *, const MINT *, MINT *);
void msub(const MINT *, const MINT *, MINT *);
void mult(const MINT *, const MINT *, MINT *);
void mdiv(const MINT *, const MINT *, MINT *q, MINT *r);       /* quotient tronque vers zero */
void sdiv(const MINT *, int, MINT *q, int *r);
void gcd(const MINT *, const MINT *, MINT *);
void mpow(const MINT *a, const MINT *b, const MINT *m, MINT *c);
void rpow(const MINT *a, int n, MINT *c);
void msqrt(const MINT *, MINT *racine, MINT *reste);
int mcmp(const MINT *, const MINT *);
int min(MINT *);                                 /* lit un nombre sur l'entree ; 0 ou EOF */
void mout(const MINT *);
#endif
