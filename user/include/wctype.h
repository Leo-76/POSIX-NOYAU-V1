/* classification des caracteres larges : seule la locale C existe */
#ifndef WCTYPE_H
#define WCTYPE_H
#include "libc.h"
#ifndef WEOF
typedef __WINT_TYPE__ wint_t;
#define WEOF ((wint_t)-1)
#endif
typedef int wctype_t;
typedef int wctrans_t;
int iswalnum(wint_t), iswalpha(wint_t), iswblank(wint_t), iswcntrl(wint_t), iswdigit(wint_t), iswgraph(wint_t);
int iswlower(wint_t), iswprint(wint_t), iswpunct(wint_t), iswspace(wint_t), iswupper(wint_t), iswxdigit(wint_t);
wint_t towlower(wint_t), towupper(wint_t);
wctype_t wctype(const char *); int iswctype(wint_t, wctype_t);
wctrans_t wctrans(const char *); wint_t towctrans(wint_t, wctrans_t);
#endif
