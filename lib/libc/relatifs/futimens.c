int futimens(int f, const struct timespec t[2]) { return (int)A(utimensat, f, 0, t, 0, 0); }
