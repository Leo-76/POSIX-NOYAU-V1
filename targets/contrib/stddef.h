/* manque dans les en-tetes de V1 ; ajoute pour la seule cible contrib */
#include_next <stddef.h>
#ifndef CONTRIB_WCHAR_T
#define CONTRIB_WCHAR_T
typedef __WCHAR_TYPE__ wchar_t;
#endif
typedef __PTRDIFF_TYPE__ ptrdiff_t;
