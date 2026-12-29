/* copie d'un fichier vers un descripteur (sys/gnu/linux) */
#ifndef SYS_SENDFILE_H
#define SYS_SENDFILE_H
#include "../libc.h"
#include "../gnu_linux.h"
ssize_t sendfile(int, int, off_t *, size_t);
#endif
