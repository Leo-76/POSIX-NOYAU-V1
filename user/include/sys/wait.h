#ifndef SYS_WAIT_H
#define SYS_WAIT_H
#include "libc.h"
typedef unsigned int id_t;
int waitid(idtype_t, id_t, siginfo_t *, int);
#endif
