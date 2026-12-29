#ifndef AS_H
#define AS_H
/* as : assembleur x86_64, syntaxe AT&T (sous-ensemble) */
#include <libc.h>
#include "../elf64.h"

typedef struct { unsigned char *p; size_t n, cap; } Tampon;
typedef struct { char *nom; Tampon t; size_t taille; unsigned type, flags, align; Tampon rela; int rang, rang_rela; } Section;
typedef struct { char *nom; int sec, global, rang, type; long valeur, taille; } Symbole;   /* sec : -1 indefini, -2 absolu */
typedef struct { long n; int sym; } Expr;                   /* valeur = n + symbole (sym < 0 : aucun) */
enum { O_REG, O_IMM, O_MEM, O_XMM };
typedef struct { int genre, reg, taille, base, index, echelle, rip, etoile, haut;    /* haut : %ah a %bh */ Expr e; } Operande;
enum { R_64 = 1, R_PC32 = 2, R_PLT32 = 4, R_32 = 10, R_32S = 11 };

extern Section sections[];
extern int nsections, courante;
extern Symbole *symboles;
extern int nsymboles;

void erreur(const char *msg, const char *detail);
void octets(Tampon *t, const void *p, size_t n);
int section(const char *nom, unsigned flags, unsigned type);
int symbole(const char *nom);
void octet(int v);
void valeur_n(long v, int n);
void relocation(int type, int sym, long ajout);
int expression(const char **s, Expr *e);
int instruction(const char *mnemonique, Operande *op, int n);
#endif
