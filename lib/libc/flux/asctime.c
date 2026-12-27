char *asctime(const struct tm *t) { static char b[32]; strftime(b, sizeof b - 1, "%c", t); strcat(b, "\n"); return b; }
