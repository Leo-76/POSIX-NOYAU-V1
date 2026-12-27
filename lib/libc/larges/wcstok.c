wchar_t *wcstok(wchar_t *s, const wchar_t *sep, wchar_t **reste)
{
    if (!s && !(s = *reste)) return NULL;
    s += wcsspn(s, sep);
    if (!*s) return *reste = NULL;
    wchar_t *f = s + wcscspn(s, sep);
    if (*f) *f++ = 0; else f = NULL;
    *reste = f;
    return s;
}
