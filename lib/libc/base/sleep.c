unsigned sleep(unsigned s) { struct timespec t = { s, 0 }, r = { 0, 0 }; return nanosleep(&t, &r) ? r.tv_sec + (r.tv_nsec > 0) : 0; }
