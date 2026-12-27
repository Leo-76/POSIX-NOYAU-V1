int posix_spawnattr_setflags(posix_spawnattr_t *a, short d) { if (d & ~0x3f) return EINVAL; a->drapeaux = d; return 0; }
