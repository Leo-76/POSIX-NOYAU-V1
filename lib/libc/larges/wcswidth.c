int wcswidth(const wchar_t *s, size_t n)
{
    int l = 0;
    for (size_t i = 0; i < n && s[i]; i++) { if (wcwidth(s[i]) < 0) return -1; l++; }
    return l;
}
