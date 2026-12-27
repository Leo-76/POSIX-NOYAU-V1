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
