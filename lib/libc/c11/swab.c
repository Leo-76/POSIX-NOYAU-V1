void swab(const void *s, void *d, ssize_t n)
{
    const char *a = s;
    char *b = d;
    for (; n > 1; n -= 2, a += 2, b += 2) { char x = a[0]; b[0] = a[1]; b[1] = x; }
}
