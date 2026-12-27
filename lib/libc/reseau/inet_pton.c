int inet_pton(int f, const char *s, void *d)
{
    unsigned char r[16];
    if (f == AF_INET) { if (!lit4(s, r, 0)) return 0; memcpy(d, r, 4); return 1; }
    if (f == AF_INET6) { if (!lit6(s, r)) return 0; memcpy(d, r, 16); return 1; }
    errno = EAFNOSUPPORT;
    return -1;
}
