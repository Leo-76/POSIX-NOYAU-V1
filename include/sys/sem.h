#ifndef SYS_SEM_H
#define SYS_SEM_H
#include <sys/ipc.h>
int semctl(int, int, int, ...);
int semget(key_t, int, int);
int semop(int, struct sembuf *, size_t);
int semtimedop(int, struct sembuf *, size_t, const struct timespec *);
#endif
