/* surveillance de fichiers (sys/gnu/linux) */
#ifndef SYS_INOTIFY_H
#define SYS_INOTIFY_H
#include "../libc.h"
#include "../gnu_linux.h"
int inotify_init(void), inotify_init1(int), inotify_add_watch(int, const char *, unsigned int), inotify_rm_watch(int, int);
#endif
