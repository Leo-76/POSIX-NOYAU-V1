#include "libc.h"
int fchown(int, uid_t, gid_t);
int fexecve(int, char *const [], char *const []);
int getentropy(void *, size_t);
int setreuid(uid_t, uid_t);
int setregid(gid_t, gid_t);
int setresuid(uid_t, uid_t, uid_t);
int setresgid(gid_t, gid_t, gid_t);
int getresuid(uid_t *, uid_t *, uid_t *);
int getresgid(gid_t *, gid_t *, gid_t *);
/* sys/gnu/linux */
ssize_t copy_file_range(int, off_t *, int, off_t *, size_t, unsigned int);
int close_range(unsigned int, unsigned int, int);
int sethostname(const char *, size_t), setdomainname(const char *, size_t), getdomainname(char *, size_t);
