/* un nombre ne contient que des caracteres d'un octet : on convertit le debut et on reporte la position */
static size_t etroit(char *d, size_t cap, const wchar_t *s)
{
    size_t n = 0;
    while (n < cap - 1 && s[n] && (unsigned)s[n] < 128) d[n] = (char)s[n], n++;
    d[n] = 0;
    return n;
}
static unsigned long en_nombre(const wchar_t *s, wchar_t **fin, int base, int signe)
{
    size_t saut = 0; while (iswspace(s[saut])) saut++;
    char t[128], *f; etroit(t, sizeof t, s + saut);
    unsigned long v = signe ? (unsigned long)strtol(t, &f, base) : strtoul(t, &f, base);
    if (fin) *fin = (wchar_t *)(f == t ? s : s + saut + (f - t));
    return v;
}
long wcstol(const wchar_t *s, wchar_t **fin, int base) { return (long)en_nombre(s, fin, base, 1); }
