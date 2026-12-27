char *ctime_r(const time_t *t, char *b) { struct tm r; return asctime_r(localtime_r(t, &r), b); }
