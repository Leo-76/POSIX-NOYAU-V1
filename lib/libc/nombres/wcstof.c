/* caracteres larges : un octet par caractere dans la seule locale */
static long double lis_large(const wchar_t *s, wchar_t **fin, int genre)
{
    size_t n = 0;
    while (s[n] && s[n] < 256) n++;
    char *t = malloc(n + 1), *f;
    if (!t) { if (fin) *fin = (wchar_t *)s; return 0; }
    for (size_t i = 0; i <= n; i++) t[i] = i < n ? (char)s[i] : 0;
    long double r = lis_seul(t, &f, genre);
    if (fin) *fin = (wchar_t *)s + (f - t);
    free(t);
    return r;
}
float wcstof(const wchar_t *restrict s, wchar_t **restrict fin) { return (float)lis_large(s, fin, 0); }
