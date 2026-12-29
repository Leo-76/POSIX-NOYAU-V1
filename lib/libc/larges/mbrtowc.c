size_t mbrtowc(wchar_t *w, const char *s, size_t n, mbstate_t *e)
{
    (void)e;
    if (!s) return 0;
    if (!n) return (size_t)-2;
    if (__loc_utf8()) {
        static mbstate_t interne;
        if (!e) e = &interne;
        unsigned v = e->valeur; int reste = e->reste; size_t i = 0;
        if (!reste) {
            unsigned char o = s[i++];
            if (o < 0x80) { if (w) *w = o; return o != 0; }
            if (o >= 0xc2 && o <= 0xdf) v = o & 31, reste = 1;
            else if (o >= 0xe0 && o <= 0xef) v = o & 15, reste = 2;
            else if (o >= 0xf0 && o <= 0xf4) v = o & 7, reste = 3;
            else goto faux;
        }
        while (reste) {
            if (i >= n) { e->valeur = v; e->reste = reste; return (size_t)-2; }
            unsigned char o = s[i++];
            if ((o & 0xc0) != 0x80) goto faux;
            v = v << 6 | (o & 63); reste--;
        }
        e->valeur = e->reste = 0;
        if (v < 0x80 || (v >= 0xd800 && v < 0xe000) || v > 0x10ffff) goto faux;
        if (w) *w = v;
        return i;
faux:
        e->valeur = e->reste = 0; errno = EILSEQ;
        return (size_t)-1;
    }
    if (w) *w = (unsigned char)*s;
    return *s != 0;
}
