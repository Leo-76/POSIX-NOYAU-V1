time_t time(time_t *t) { struct timeval v; S1(gettimeofday, &v); if (t) *t = v.tv_sec; return v.tv_sec; }
