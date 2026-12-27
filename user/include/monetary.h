#ifndef MONETARY_H
#define MONETARY_H
#include "libc.h"
ssize_t strfmon(char *, size_t, const char *, ...);
ssize_t strfmon_l(char *, size_t, locale_t, const char *, ...);
#endif
