static int bas(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        int d = bas((unsigned char)*a) - bas((unsigned char)*b);
        if (d || !*a) return d;
    }
    return 0;
}
