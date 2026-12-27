#ifndef POLL_H
#define POLL_H
#include "libc.h"
int poll(struct pollfd *, nfds_t, int);
int ppoll(struct pollfd *, nfds_t, const struct timespec *, const sigset_t *);
#endif
