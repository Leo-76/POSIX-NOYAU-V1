/* attributs etendus (sys/gnu/linux) */
#ifndef SYS_XATTR_H
#define SYS_XATTR_H
#include "../libc.h"
#include "../gnu_linux.h"
int setxattr(const char *, const char *, const void *, size_t, int), lsetxattr(const char *, const char *, const void *, size_t, int);
int fsetxattr(int, const char *, const void *, size_t, int);
ssize_t getxattr(const char *, const char *, void *, size_t), lgetxattr(const char *, const char *, void *, size_t);
ssize_t fgetxattr(int, const char *, void *, size_t);
ssize_t listxattr(const char *, char *, size_t), llistxattr(const char *, char *, size_t), flistxattr(int, char *, size_t);
int removexattr(const char *, const char *), lremovexattr(const char *, const char *), fremovexattr(int, const char *);
#endif
