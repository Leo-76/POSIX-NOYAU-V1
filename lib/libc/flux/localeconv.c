struct lconv *localeconv(void) { static struct lconv l = { ".", "", "" }; return &l; }
