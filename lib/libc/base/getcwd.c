char *getcwd(char *b, size_t n) { return S2(getcwd, b, n) < 0 ? NULL : b; }
