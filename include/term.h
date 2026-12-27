/* Descriptions de terminaux. Le format compile est propre a ce systeme (tic l'ecrit, lui seul le lit). */
#ifndef TERM_H
#define TERM_H
#include "libc.h"
#include "term_noms.h"
#ifndef OK
#define OK 0
#define ERR (-1)
#endif
typedef struct terminal { char *noms; int n; struct capacite { char type; char *nom, *valeur; } *c; int fd; } TERMINAL;
extern TERMINAL *cur_term;
int setupterm(char *, int, int *);
int restartterm(char *, int, int *);
TERMINAL *set_curterm(TERMINAL *);
int del_curterm(TERMINAL *);
int tigetflag(const char *);
int tigetnum(const char *);
char *tigetstr(const char *);
char *tparm(const char *, long, long, long, long, long, long, long, long, long);
char *tiparm(const char *, ...);
int tputs(const char *, int, int (*)(int));
int putp(const char *);
/* a l'usage de tic et infocmp : une description source, rangee dans un TERMINAL */
TERMINAL *__ti_analyse(const char *texte, const char **suite, int *ligne_fausse);
TERMINAL *__ti_charge(const char *nom);
int __ti_compile(TERMINAL *, const char *dossier);
TERMINAL *__ti_lit_compile(const char *chemin);
extern int __ti_environnement;             /* 0 : taille prise dans la seule description */
extern const char *__ti_source;           /* fichier en cours de compilation, pour "use=" */
#endif
