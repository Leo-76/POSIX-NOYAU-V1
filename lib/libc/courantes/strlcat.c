size_t strlcat(char *d, const char *s, size_t n)
{
    size_t l = strnlen(d, n);
    return l == n ? n + strlen(s) : l + strlcpy(d + l, s, n - l);
}
