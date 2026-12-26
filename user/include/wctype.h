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
int iswalnum_l(wint_t, locale_t), iswalpha_l(wint_t, locale_t), iswblank_l(wint_t, locale_t), iswcntrl_l(wint_t, locale_t);
int iswdigit_l(wint_t, locale_t), iswgraph_l(wint_t, locale_t), iswlower_l(wint_t, locale_t), iswprint_l(wint_t, locale_t);
int iswpunct_l(wint_t, locale_t), iswspace_l(wint_t, locale_t), iswupper_l(wint_t, locale_t), iswxdigit_l(wint_t, locale_t);
wint_t towlower_l(wint_t, locale_t), towupper_l(wint_t, locale_t);
wctype_t wctype_l(const char *, locale_t); int iswctype_l(wint_t, wctype_t, locale_t);
wctrans_t wctrans_l(const char *, locale_t); wint_t towctrans_l(wint_t, wctrans_t, locale_t);
#endif
