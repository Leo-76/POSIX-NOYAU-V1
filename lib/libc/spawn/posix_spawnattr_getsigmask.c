int posix_spawnattr_getsigmask(const posix_spawnattr_t *a, sigset_t *s) { *s = a->masque; return 0; }
