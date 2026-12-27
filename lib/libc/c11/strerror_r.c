int strerror_r(int e, char *d, size_t n)
{
    const char *m = strerror(e);
    size_t l = strlen(m);
    if (n) { size_t k = l < n ? l : n - 1; memcpy(d, m, k); d[k] = 0; }
    return l < n ? 0 : ERANGE;
}
