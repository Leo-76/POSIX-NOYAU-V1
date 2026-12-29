/* signaux lus comme un fichier (sys/gnu/linux) */
#ifndef SYS_SIGNALFD_H
#define SYS_SIGNALFD_H
#include "../libc.h"
#include "../gnu_linux.h"
int signalfd(int, const sigset_t *, int);
#endif
