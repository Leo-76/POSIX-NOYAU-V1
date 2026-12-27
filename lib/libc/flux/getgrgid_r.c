int getgrgid_r(gid_t id, struct group *g, char *t, size_t n, struct group **r) { return gr_r(NULL, id, g, t, n, r); }
