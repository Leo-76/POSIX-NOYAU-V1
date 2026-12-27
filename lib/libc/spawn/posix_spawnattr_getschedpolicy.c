int posix_spawnattr_getschedpolicy(const posix_spawnattr_t *a, int *p) { *p = a->politique; return 0; }
