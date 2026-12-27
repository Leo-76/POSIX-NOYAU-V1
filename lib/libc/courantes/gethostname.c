int gethostname(char *d, size_t n)
{
    struct utsname u;
    if (uname(&u)) return -1;
    if (n) { strncpy(d, u.nodename, n); d[n - 1] = 0; }
    return 0;
}
