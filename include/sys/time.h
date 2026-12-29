#include "../libc.h"
#ifndef SYS_TIME_ITIMER
#define SYS_TIME_ITIMER
#define ITIMER_REAL 0
#define ITIMER_VIRTUAL 1
#define ITIMER_PROF 2
struct itimerval { struct timeval it_interval, it_value; };
int settimeofday(const struct timeval *, const void *);
int getitimer(int, struct itimerval *), setitimer(int, const struct itimerval *, struct itimerval *);
#endif
