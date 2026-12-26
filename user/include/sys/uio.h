#ifndef SYS_UIO_H
#define SYS_UIO_H
#include "../libc.h"
struct iovec { void *iov_base; size_t iov_len; };
#define IOV_MAX 16
ssize_t readv(int, const struct iovec *, int), writev(int, const struct iovec *, int);
#endif
