/* octets ecrits dans d (4 au plus), -1 si le caractere n'existe pas dans le jeu */
static int ecrit_car(int code, unsigned c, unsigned char *d)
{
    switch (code) {
    case C_ASCII: case C_LATIN1: if (c > (code == C_ASCII ? 127u : 255u)) return -1; *d = c; return 1;
    case C_UTF8:
        if (c < 0x80) { *d = c; return 1; }
        if (c < 0x800) { d[0] = 0xc0 | c >> 6; d[1] = 0x80 | (c & 63); return 2; }
        if (c < 0x10000) { d[0] = 0xe0 | c >> 12; d[1] = 0x80 | (c >> 6 & 63); d[2] = 0x80 | (c & 63); return 3; }
        d[0] = 0xf0 | c >> 18; d[1] = 0x80 | (c >> 12 & 63); d[2] = 0x80 | (c >> 6 & 63); d[3] = 0x80 | (c & 63); return 4;
    case C_UTF16LE: case C_UTF16BE: {
        int b = code == C_UTF16BE, n = 2;
        unsigned u = c;
        if (c >= 0x10000) { u = 0xd800 + ((c - 0x10000) >> 10); unsigned v = 0xdc00 + ((c - 0x10000) & 1023); d[2 + !b] = v >> 8; d[2 + b] = v; n = 4; }
        d[!b] = u >> 8; d[b] = u;
        return n;
    }
    default:
        for (int i = 0; i < 4; i++) d[code == C_UTF32BE ? 3 - i : i] = c >> (8 * i);
        return 4;
    }
}
size_t iconv(iconv_t c, char **e, size_t *ne, char **s, size_t *ns)
{
    if (!e || !*e) return 0;                /* aucun etat a remettre a zero */
    size_t irreversibles = 0;
    int faux = 0;
    while (*ne) {
        unsigned x;
        unsigned char t[4];
        int l = lit_car(c->de, (const unsigned char *)*e, *ne, &x);
        if (l <= 0) {
            if (l < 0 && c->ignore) { ++*e; --*ne; faux = 1; continue; }
            errno = l ? EILSEQ : EINVAL;
            return (size_t)-1;
        }
        int m = ecrit_car(c->vers, x, t);
        if (m < 0) {
            if (c->ignore) { *e += l; *ne -= l; faux = 1; continue; }
            m = ecrit_car(c->vers, '?', t);
            irreversibles++;
        }
        if ((size_t)m > *ns) { errno = E2BIG; return (size_t)-1; }
        memcpy(*s, t, m);
        *s += m; *ns -= m; *e += l; *ne -= l;
    }
    if (faux) { errno = EILSEQ; return (size_t)-1; }
    return irreversibles;
}
