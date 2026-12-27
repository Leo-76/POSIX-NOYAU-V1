char *dcgettext(const char *d, const char *id, int c) { return dcngettext(d, id, NULL, 1, c); }
