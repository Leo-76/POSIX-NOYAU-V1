long fpathconf(int f, int n) { struct stat s; return fstat(f, &s) ? -1 : conf(n); }
