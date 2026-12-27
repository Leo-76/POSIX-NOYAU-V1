char *asctime_r(const struct tm *t, char *b) { strftime(b, 25, "%c", t); strcat(b, "\n"); return b; }
