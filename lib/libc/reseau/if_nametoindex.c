/* ---------- interfaces : la boucle locale seulement ---------- */
unsigned if_nametoindex(const char *n) { if (!strcmp(n, "lo")) return 1; errno = ENODEV; return 0; }
