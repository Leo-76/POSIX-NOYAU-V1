/* octets lus, 0 si la suite est incomplete, -1 si elle est fausse */
static int lit_car(int code, const unsigned char *s, size_t n, unsigned *c)
{
    switch (code) {
    case C_ASCII: if (*s > 127) return -1; *c = *s; return 1;
    case C_LATIN1: *c = *s; return 1;
    case C_UTF8: {
        int l = *s < 0x80 ? 1 : *s >= 0xc2 && *s < 0xe0 ? 2 : (*s & 0xf0) == 0xe0 ? 3 : *s >= 0xf0 && *s < 0xf5 ? 4 : -1;
        if (l < 0) return -1;
        unsigned v = l == 1 ? *s : *s & (0x7f >> l);
        for (int i = 1; i < l; i++) { if ((size_t)i >= n) return 0; if ((s[i] & 0xc0) != 0x80) return -1; v = v << 6 | (s[i] & 0x3f); }
        if ((l == 3 && (v < 0x800 || (v >= 0xd800 && v < 0xe000))) || (l == 4 && (v < 0x10000 || v > 0x10ffff))) return -1;
        *c = v;
        return l;
    }
    case C_UTF16LE: case C_UTF16BE: {
        int b = code == C_UTF16BE;
        if (n < 2) return 0;
        unsigned u = b ? s[0] << 8 | s[1] : s[1] << 8 | s[0];
        if (u >= 0xdc00 && u < 0xe000) return -1;
        if (u < 0xd800 || u >= 0xe000) { *c = u; return 2; }
        if (n < 4) return 0;
        unsigned v = b ? s[2] << 8 | s[3] : s[3] << 8 | s[2];
        if (v < 0xdc00 || v >= 0xe000) return -1;
        *c = 0x10000 + ((u - 0xd800) << 10) + (v - 0xdc00);
        return 4;
    }
    default:
        if (n < 4) return 0;
        *c = code == C_UTF32BE ? (unsigned)s[0] << 24 | s[1] << 16 | s[2] << 8 | s[3] : (unsigned)s[3] << 24 | s[2] << 16 | s[1] << 8 | s[0];
        return *c > 0x10ffff || (*c >= 0xd800 && *c < 0xe000) ? -1 : 4;
    }
}
