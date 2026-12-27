int posix_spawnattr_setsigdefault(posix_spawnattr_t *a, const sigset_t *s) { a->defauts = *s; return 0; }
