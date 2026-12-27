int posix_spawnattr_setpgroup(posix_spawnattr_t *a, pid_t p) { a->pgroupe = p; return 0; }
