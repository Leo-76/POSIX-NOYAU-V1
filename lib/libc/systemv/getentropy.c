int getentropy(void *d, size_t n) { return n > 256 ? (errno = EINVAL, -1) : (int)S2(getrandom, d, n); }
