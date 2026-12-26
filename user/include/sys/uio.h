#ifndef SYS_UIO_H
#define SYS_UIO_H
#include "../libc.h"
#ifndef __IOVEC
#define __IOVEC
struct iovec { void *iov_base; size_t iov_len; };
#endif
#define IOV_MAX 16
ssize_t readv(int, const struct iovec *, int), writev(int, const struct iovec *, int);
#endif
