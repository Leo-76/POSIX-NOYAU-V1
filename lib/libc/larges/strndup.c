char *strndup(const char *s, size_t n)
{
    size_t l = 0; while (l < n && s[l]) l++;
    char *d = malloc(l + 1);
    if (d) memcpy(d, s, l), d[l] = 0;
    return d;
}
