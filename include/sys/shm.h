#ifndef SYS_SHM_H
#define SYS_SHM_H
#include <sys/ipc.h>
#define SHMLBA 4096
void *shmat(int, const void *, int);
int shmctl(int, int, struct shmid_ds *);
int shmdt(const void *);
int shmget(key_t, size_t, int);
#endif
