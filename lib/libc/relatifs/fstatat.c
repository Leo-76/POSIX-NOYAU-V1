int fstatat(int d, const char *p, struct stat *s, int f) { return (int)A(fstatat, d, p, s, f, 0); }
