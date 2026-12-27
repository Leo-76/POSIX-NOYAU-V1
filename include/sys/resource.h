#ifndef SYS_RESOURCE_H
#define SYS_RESOURCE_H
#include "../libc.h"
typedef unsigned long rlim_t;
#ifndef ID_T
#define ID_T
typedef unsigned int id_t;
#endif
#define RLIM_INFINITY (~0UL)
#define RLIM_SAVED_MAX RLIM_INFINITY
#define RLIM_SAVED_CUR RLIM_INFINITY
enum { RLIMIT_CORE, RLIMIT_CPU, RLIMIT_DATA, RLIMIT_FSIZE, RLIMIT_NOFILE, RLIMIT_STACK, RLIMIT_AS };
struct rlimit { rlim_t rlim_cur, rlim_max; };
#define RUSAGE_SELF 0
#define RUSAGE_CHILDREN (-1)
struct rusage { struct timeval ru_utime, ru_stime; };
int getpriority(int, id_t), setpriority(int, id_t, int);
int getrlimit(int, struct rlimit *), setrlimit(int, const struct rlimit *), getrusage(int, struct rusage *);
#endif
