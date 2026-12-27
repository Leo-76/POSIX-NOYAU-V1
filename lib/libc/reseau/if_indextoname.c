char *if_indextoname(unsigned i, char *n) { if (i != 1) { errno = ENXIO; return NULL; } strcpy(n, "lo"); return n; }
