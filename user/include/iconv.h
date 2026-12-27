/* conversions : US-ASCII, ISO-8859-1, UTF-8, UTF-16(LE, BE) et UTF-32(LE, BE) */
#ifndef ICONV_H
#define ICONV_H
#include "libc.h"
typedef struct __iconv *iconv_t;
iconv_t iconv_open(const char *, const char *);
size_t iconv(iconv_t, char **, size_t *, char **, size_t *);
int iconv_close(iconv_t);
#endif
