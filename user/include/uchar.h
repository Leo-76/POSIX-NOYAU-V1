/* char16_t et char32_t ; comme dans le reste de la bibliotheque, un caractere vaut un octet */
#ifndef UCHAR_H
#define UCHAR_H
#include "wchar.h"
typedef uint16_t char16_t;
typedef uint32_t char32_t;
size_t mbrtoc16(char16_t *, const char *, size_t, mbstate_t *), c16rtomb(char *, char16_t, mbstate_t *);
size_t mbrtoc32(char32_t *, const char *, size_t, mbstate_t *), c32rtomb(char *, char32_t, mbstate_t *);
#endif
