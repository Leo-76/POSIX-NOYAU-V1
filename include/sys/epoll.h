/* epoll (sys/gnu/linux) */
#ifndef SYS_EPOLL_H
#define SYS_EPOLL_H
#include "../libc.h"
#include "../gnu_linux.h"
int epoll_create(int), epoll_create1(int);
int epoll_ctl(int, int, int, struct epoll_event *), epoll_wait(int, struct epoll_event *, int, int);
int epoll_pwait(int, struct epoll_event *, int, int, const sigset_t *);
#endif
