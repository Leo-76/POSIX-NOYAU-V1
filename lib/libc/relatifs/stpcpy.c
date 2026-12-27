char *stpcpy(char *restrict d, const char *restrict s) { while ((*d = *s++)) d++; return d; }
