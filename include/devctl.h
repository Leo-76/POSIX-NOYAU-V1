#ifndef DEVCTL_H
#define DEVCTL_H
#include "libc.h"
int posix_devctl(int, int, void *restrict, size_t, int *restrict);
#endif
