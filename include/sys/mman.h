/* Projections memoire et memoire partagee POSIX */
#ifndef SYS_MMAN_H
#define SYS_MMAN_H
#include "../libc.h"
#define MAP_FAILED ((void *)-1)
#define MAP_ANON MAP_ANONYMOUS
#define MCL_CURRENT 1
#define MCL_FUTURE 2
void *mmap(void *, size_t, int, int, int, off_t);
int munmap(void *, size_t), mprotect(void *, size_t, int), msync(void *, size_t, int);
int mlock(const void *, size_t), munlock(const void *, size_t), mlockall(int), munlockall(void);
/* sys/gnu/linux */
#include "../gnu_linux.h"
int memfd_create(const char *, unsigned int), mincore(void *, size_t, unsigned char *), madvise(void *, size_t, int);
void *mremap(void *, size_t, size_t, int);
int shm_open(const char *, int, mode_t), shm_unlink(const char *);
#endif
