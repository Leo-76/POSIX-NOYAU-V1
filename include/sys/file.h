/* verrou de fichier entier (sys/gnu/linux) */
#ifndef SYS_FILE_H
#define SYS_FILE_H
#include "../libc.h"
#include "../gnu_linux.h"
int flock(int, int);
#endif
