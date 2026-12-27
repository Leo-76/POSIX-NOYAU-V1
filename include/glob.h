#ifndef GLOB_H
#define GLOB_H
#include "libc.h"
typedef struct { size_t gl_pathc; char **gl_pathv; size_t gl_offs; size_t __cap; } glob_t;
#define GLOB_APPEND 1
#define GLOB_DOOFFS 2
#define GLOB_ERR 4
#define GLOB_MARK 8
#define GLOB_NOCHECK 16
#define GLOB_NOESCAPE 32
#define GLOB_NOSORT 64
#define GLOB_ABORTED (-1)
#define GLOB_NOMATCH (-2)
#define GLOB_NOSPACE (-3)
int glob(const char *, int, int (*)(const char *, int), glob_t *);
void globfree(glob_t *);
#endif
