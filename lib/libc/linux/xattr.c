static int pose(long cible, const char *nom, const void *v, size_t n, int f, int genre) { return (int)A(setxattr, cible, nom, v, n, genre | f << 8); }
int setxattr(const char *c, const char *nom, const void *v, size_t n, int f) { return pose((long)c, nom, v, n, f, XATTR_PAR_CHEMIN); }
int lsetxattr(const char *c, const char *nom, const void *v, size_t n, int f) { return pose((long)c, nom, v, n, f, XATTR_PAR_LIEN); }
int fsetxattr(int fd, const char *nom, const void *v, size_t n, int f) { return pose(fd, nom, v, n, f, XATTR_PAR_FD); }
ssize_t getxattr(const char *c, const char *nom, void *v, size_t n) { return A(getxattr, c, nom, v, n, XATTR_PAR_CHEMIN); }
ssize_t lgetxattr(const char *c, const char *nom, void *v, size_t n) { return A(getxattr, c, nom, v, n, XATTR_PAR_LIEN); }
ssize_t fgetxattr(int fd, const char *nom, void *v, size_t n) { return A(getxattr, fd, nom, v, n, XATTR_PAR_FD); }
ssize_t listxattr(const char *c, char *t, size_t n) { return A(listxattr, c, t, n, XATTR_PAR_CHEMIN, 0); }
ssize_t llistxattr(const char *c, char *t, size_t n) { return A(listxattr, c, t, n, XATTR_PAR_LIEN, 0); }
ssize_t flistxattr(int fd, char *t, size_t n) { return A(listxattr, fd, t, n, XATTR_PAR_FD, 0); }
int removexattr(const char *c, const char *nom) { return (int)A(removexattr, c, nom, XATTR_PAR_CHEMIN, 0, 0); }
int lremovexattr(const char *c, const char *nom) { return (int)A(removexattr, c, nom, XATTR_PAR_LIEN, 0, 0); }
int fremovexattr(int fd, const char *nom) { return (int)A(removexattr, fd, nom, XATTR_PAR_FD, 0, 0); }
