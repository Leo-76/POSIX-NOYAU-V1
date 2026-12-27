#ifndef SYS_STATVFS_H
#define SYS_STATVFS_H
#include "../libc.h"
typedef unsigned long fsblkcnt_t, fsfilcnt_t;
int statvfs(const char *, struct statvfs *), fstatvfs(int, struct statvfs *);
#endif
