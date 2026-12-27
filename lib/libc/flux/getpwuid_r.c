int getpwuid_r(uid_t u, struct passwd *p, char *t, size_t n, struct passwd **r) { return pw_r(NULL, u, p, t, n, r); }
