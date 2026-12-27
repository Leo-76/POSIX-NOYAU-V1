int napms(int ms) { struct timespec t = { ms / 1000, (ms % 1000) * 1000000L }; if (ms > 0) nanosleep(&t, NULL); return OK; }
