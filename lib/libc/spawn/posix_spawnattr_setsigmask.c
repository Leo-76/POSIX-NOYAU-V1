int posix_spawnattr_setsigmask(posix_spawnattr_t *a, const sigset_t *s) { a->masque = *s; return 0; }
