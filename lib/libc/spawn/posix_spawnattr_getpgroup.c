int posix_spawnattr_getpgroup(const posix_spawnattr_t *a, pid_t *p) { *p = a->pgroupe; return 0; }
