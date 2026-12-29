/* minuteur lu comme un fichier (sys/gnu/linux) */
#ifndef SYS_TIMERFD_H
#define SYS_TIMERFD_H
#include "../libc.h"
#include "../gnu_linux.h"
int timerfd_create(int, int), timerfd_gettime(int, struct itimerspec *);
int timerfd_settime(int, int, const struct itimerspec *, struct itimerspec *);
#endif
