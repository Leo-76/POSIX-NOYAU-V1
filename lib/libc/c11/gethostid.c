long gethostid(void) { char n[64] = ""; gethostname(n, sizeof n - 1); unsigned h = 2166136261u; for (char *p = n; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u; return (int)h; }
