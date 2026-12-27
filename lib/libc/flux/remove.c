int remove(const char *p) { struct stat s; if (stat(p, &s)) return -1; return S_ISDIR(s.st_mode) ? rmdir(p) : unlink(p); }
