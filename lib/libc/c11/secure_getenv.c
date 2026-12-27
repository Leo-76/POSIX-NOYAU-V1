char *secure_getenv(const char *n) { return getuid() == geteuid() && getgid() == getegid() ? getenv(n) : NULL; }
