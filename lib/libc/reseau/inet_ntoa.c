char *inet_ntoa(struct in_addr a) { static char b[16]; inet_ntop(AF_INET, &a, b, sizeof b); return b; }
