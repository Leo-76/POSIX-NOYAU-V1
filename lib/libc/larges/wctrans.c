wctrans_t wctrans(const char *n) { return !strcmp(n, "tolower") ? 1 : !strcmp(n, "toupper") ? 2 : 0; }
