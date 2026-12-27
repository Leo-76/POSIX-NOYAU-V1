int usleep(unsigned u) { struct timespec t = { u / 1000000, (u % 1000000) * 1000L }; return nanosleep(&t, NULL); }
