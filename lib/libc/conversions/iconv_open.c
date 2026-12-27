/* ---------- iconv ---------- */
enum { C_ASCII = 1, C_LATIN1, C_UTF8, C_UTF16LE, C_UTF16BE, C_UTF32LE, C_UTF32BE };
struct __iconv { int de, vers, ignore; };
static int code_de(const char *n, int *ignore)
{
    static const struct { const char *n; int c; } t[] = { { "USASCII", C_ASCII }, { "ASCII", C_ASCII }, { "ANSIX3.41968", C_ASCII }, { "646", C_ASCII },
        { "ISO88591", C_LATIN1 }, { "LATIN1", C_LATIN1 }, { "UTF8", C_UTF8 }, { "UTF16LE", C_UTF16LE }, { "UTF16BE", C_UTF16BE }, { "UTF16", C_UTF16BE },
        { "UTF32LE", C_UTF32LE }, { "UTF32BE", C_UTF32BE }, { "UTF32", C_UTF32BE } };
    char x[32];
    int k = 0;
    if (!*n) return C_ASCII;                /* le jeu de la locale C */
    for (; *n && *n != '/' && k < 31; n++) if (*n != '-' && *n != '_') x[k++] = toupper((unsigned char)*n);
    x[k] = 0;
    if (ignore && strstr(n, "IGNORE")) *ignore = 1;
    for (size_t i = 0; i < sizeof t / sizeof *t; i++) if (!strcmp(x, t[i].n)) return t[i].c;
    return 0;
}
iconv_t iconv_open(const char *vers, const char *de)
{
    struct __iconv c = { 0 };
    c.vers = code_de(vers, &c.ignore); c.de = code_de(de, NULL);
    if (!c.vers || !c.de) { errno = EINVAL; return (iconv_t)-1; }
    struct __iconv *p = malloc(sizeof *p);
    if (!p) return (iconv_t)-1;
    *p = c;
    return p;
}
