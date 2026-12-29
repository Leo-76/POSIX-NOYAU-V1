/* caracteres larges, locale C : un octet par caractere. Pas encore d'entrees-sorties larges. */
#ifndef WCHAR_H
#define WCHAR_H
#include "libc.h"
#include "wctype.h"
typedef __WCHAR_TYPE__ wchar_t;
typedef struct { unsigned valeur; int reste; } mbstate_t;
#define WCHAR_MIN (-__WCHAR_MAX__ - 1)
#define WCHAR_MAX __WCHAR_MAX__
wint_t btowc(int); int wctob(wint_t); int mbsinit(const mbstate_t *);
FILE *open_wmemstream(wchar_t **, size_t *);
size_t mbrtowc(wchar_t *, const char *, size_t, mbstate_t *), wcrtomb(char *, wchar_t, mbstate_t *), mbrlen(const char *, size_t, mbstate_t *);
size_t mbsrtowcs(wchar_t *, const char **, size_t, mbstate_t *), wcsrtombs(char *, const wchar_t **, size_t, mbstate_t *);
size_t wcslen(const wchar_t *), wcsnlen(const wchar_t *, size_t), wcsspn(const wchar_t *, const wchar_t *), wcscspn(const wchar_t *, const wchar_t *);
size_t wcsxfrm(wchar_t *, const wchar_t *, size_t);
wchar_t *wcscpy(wchar_t *, const wchar_t *), *wcsncpy(wchar_t *, const wchar_t *, size_t), *wcscat(wchar_t *, const wchar_t *);
wchar_t *wcsncat(wchar_t *, const wchar_t *, size_t), *wcschr(const wchar_t *, wchar_t), *wcsrchr(const wchar_t *, wchar_t);
wchar_t *wcspbrk(const wchar_t *, const wchar_t *), *wcsstr(const wchar_t *, const wchar_t *), *wcsdup(const wchar_t *);
wchar_t *wcstok(wchar_t *, const wchar_t *, wchar_t **);
int wcscmp(const wchar_t *, const wchar_t *), wcsncmp(const wchar_t *, const wchar_t *, size_t), wcscoll(const wchar_t *, const wchar_t *);
int wcwidth(wchar_t), wcswidth(const wchar_t *, size_t);
wchar_t *wmemcpy(wchar_t *, const wchar_t *, size_t), *wmemmove(wchar_t *, const wchar_t *, size_t), *wmemset(wchar_t *, wchar_t, size_t);
wchar_t *wmemchr(const wchar_t *, wchar_t, size_t); int wmemcmp(const wchar_t *, const wchar_t *, size_t);
float wcstof(const wchar_t *, wchar_t **); double wcstod(const wchar_t *, wchar_t **); long double wcstold(const wchar_t *, wchar_t **);
long wcstol(const wchar_t *, wchar_t **, int); unsigned long wcstoul(const wchar_t *, wchar_t **, int);
size_t mbsnrtowcs(wchar_t *, const char **, size_t, size_t, mbstate_t *), wcsnrtombs(char *, const wchar_t **, size_t, size_t, mbstate_t *);
wchar_t *wcpcpy(wchar_t *, const wchar_t *), *wcpncpy(wchar_t *, const wchar_t *, size_t);
int wcscasecmp(const wchar_t *, const wchar_t *), wcsncasecmp(const wchar_t *, const wchar_t *, size_t);
int wcscoll_l(const wchar_t *, const wchar_t *, locale_t); size_t wcsxfrm_l(wchar_t *, const wchar_t *, size_t, locale_t);
int wcscasecmp_l(const wchar_t *, const wchar_t *, locale_t), wcsncasecmp_l(const wchar_t *, const wchar_t *, size_t, locale_t);
/* flux larges : un caractere vaut un octet */
int fwide(FILE *, int);
wint_t fgetwc(FILE *), getwc(FILE *), getwchar(void), fputwc(wchar_t, FILE *), putwc(wchar_t, FILE *), putwchar(wchar_t), ungetwc(wint_t, FILE *);
wchar_t *fgetws(wchar_t *, int, FILE *); int fputws(const wchar_t *, FILE *);
int fwprintf(FILE *, const wchar_t *, ...), wprintf(const wchar_t *, ...), swprintf(wchar_t *, size_t, const wchar_t *, ...);
int vfwprintf(FILE *, const wchar_t *, va_list), vwprintf(const wchar_t *, va_list), vswprintf(wchar_t *, size_t, const wchar_t *, va_list);
int fwscanf(FILE *, const wchar_t *, ...), wscanf(const wchar_t *, ...), swscanf(const wchar_t *, const wchar_t *, ...);
int vfwscanf(FILE *, const wchar_t *, va_list), vwscanf(const wchar_t *, va_list), vswscanf(const wchar_t *, const wchar_t *, va_list);
size_t wcslcpy(wchar_t *, const wchar_t *, size_t), wcslcat(wchar_t *, const wchar_t *, size_t);
long long wcstoll(const wchar_t *, wchar_t **, int); unsigned long long wcstoull(const wchar_t *, wchar_t **, int);
intmax_t wcstoimax(const wchar_t *, wchar_t **, int); uintmax_t wcstoumax(const wchar_t *, wchar_t **, int);
struct tm; size_t wcsftime(wchar_t *, size_t, const wchar_t *, const struct tm *);
wchar_t *wcschr(const wchar_t *, wchar_t);
#endif
