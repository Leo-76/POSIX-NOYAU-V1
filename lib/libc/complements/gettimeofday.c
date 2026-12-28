#include <sys/time.h>
int gettimeofday(struct timeval *t, void *fuseau) { return syscall(SYS_gettimeofday, (long)t, 0, 0); }
int getitimer(int q, struct itimerval *v) { return syscall(SYS_getitimer, q, (long)v, 0); }
int setitimer(int q, const struct itimerval *v, struct itimerval *ancien) { return syscall(SYS_setitimer, q, (long)v, (long)ancien); }
