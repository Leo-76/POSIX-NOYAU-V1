/* reglages du processus (sys/gnu/linux) */
#ifndef SYS_PRCTL_H
#define SYS_PRCTL_H
#include "../libc.h"
#include "../gnu_linux.h"
int prctl(int, ...);
#endif
