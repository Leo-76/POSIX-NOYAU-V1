/* ---------- temps : le fuseau vient de TZ, sans heure d'ete ---------- */
int timespec_get(struct timespec *t, int base) { return base == TIME_UTC && !clock_gettime(CLOCK_REALTIME, t) ? base : 0; }
