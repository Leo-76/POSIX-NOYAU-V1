/* compteur lu comme un fichier (sys/gnu/linux) */
#ifndef SYS_EVENTFD_H
#define SYS_EVENTFD_H
#include "../libc.h"
#include "../gnu_linux.h"
int eventfd(unsigned int, int), eventfd_read(int, eventfd_t *), eventfd_write(int, eventfd_t);
#endif
