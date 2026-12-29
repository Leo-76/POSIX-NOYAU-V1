/* libexecinfo (-l execinfo) : pile des appels par parcours des cadres.
   Le code parcouru doit etre compile avec -fno-omit-frame-pointer (sinon la liste est
   incomplete). Les programmes n'ont pas de table de symboles : on n'obtient que des
   adresses, pas de noms de fonctions. */
#ifndef EXECINFO_H
#define EXECINFO_H
#include <libc.h>

/* range au plus n adresses de retour, la plus proche d'abord ; rend leur nombre */
size_t backtrace(void **, size_t);
/* un tableau de textes "0x...", a liberer par un seul free */
char **backtrace_symbols(void *const *, size_t);
int backtrace_symbols_fd(void *const *, size_t, int);
#endif
