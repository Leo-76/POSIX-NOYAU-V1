char *dgettext(const char *d, const char *id) { return dcngettext(d, id, NULL, 1, LC_MESSAGES); }
