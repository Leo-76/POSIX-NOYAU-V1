size_t __formate_flottant(char *, size_t, size_t, long double, int, int, int, int, int, int, int, int, int);
int vsnprintf(char *d, size_t cap, const char *f, va_list a)
{
    size_t n = 0;
/* c est toujours evalue : il peut avancer un pointeur, meme quand la sortie est tronquee */
#define MET(c) do { char o_ = (c); if (n + 1 < cap) d[n] = o_; n++; } while (0)
    for (; *f; f++) {
        if (*f != '%') { MET(*f); continue; }
        int gauche = 0, zero = 0, plus = 0, blanc = 0, diese = 0, larg = 0, prec = -1, lng = 0;
        for (f++;; f++) {
            if (*f == '-') gauche = 1; else if (*f == '0') zero = 1; else if (*f == '+') plus = 1;
            else if (*f == ' ') blanc = 1; else if (*f == '#') diese = 1; else break;
        }
        if (*f == '*') { larg = va_arg(a, int); f++; if (larg < 0) gauche = 1, larg = -larg; }
        else while (isdigit(*f)) larg = larg * 10 + *f++ - '0';
        if (*f == '.') {
            prec = 0;
            if (*++f == '*') { prec = va_arg(a, int); f++; }
            else while (isdigit(*f)) prec = prec * 10 + *f++ - '0';
        }
        int courte = 0, longue = 0;
        for (;; f++) { if (*f == 'L') longue = 1; else if (*f == 'l' || *f == 'z' || *f == 'j' || *f == 't') lng = 1; else if (*f == 'h') courte++; else break; }
        char t[32], *s = t + sizeof t - 1, prefixe[3] = { 0 }; *s = 0;
        int l, zeros = 0;
        if (!*f) break;
        if (strchr("aAeEfFgG", *f)) {
            long double x = longue ? va_arg(a, long double) : va_arg(a, double);
            n = __formate_flottant(d, cap, n, x, *f, larg, prec, gauche, zero && !gauche, plus, blanc, diese, longue);
            continue;
        }
        if (*f == 's' && lng) {                 /* chaine large : un octet par caractere */
            const int *w = va_arg(a, const int *);
            if (!w) { static const int rien[] = { '(', 'n', 'u', 'l', 'l', ')', 0 }; w = rien; }
            for (l = 0; (prec < 0 || l < prec) && w[l]; l++) {}
            for (int i = l; !gauche && i < larg; i++) MET(' ');
            for (int i = 0; i < l; i++) MET(w[i]);
            for (int i = l; gauche && i < larg; i++) MET(' ');
            continue;
        }
        if (*f == 's') {
            s = va_arg(a, char *); if (!s) s = "(null)";
            for (l = 0; (prec < 0 || l < prec) && s[l]; l++) {}
        } else if (*f == 'c') { *--s = (char)va_arg(a, int); l = 1; }
        else if (*f == '%') { *--s = '%'; l = 1; }
        else if (*f == 'n') { *va_arg(a, int *) = (int)n; continue; }
        else {
            int signe = *f == 'd' || *f == 'i', base = *f == 'x' || *f == 'X' || *f == 'p' ? 16 : *f == 'o' ? 8 : 10;
            unsigned long v;
            if (*f == 'p') { v = (unsigned long)va_arg(a, void *); diese = 1; }
            else if (signe) {
                long x = lng ? va_arg(a, long) : va_arg(a, int);
                if (courte == 1) x = (short)x; else if (courte) x = (signed char)x;
                if (x < 0) prefixe[0] = '-'; else if (plus) prefixe[0] = '+'; else if (blanc) prefixe[0] = ' ';
                v = x < 0 ? -(unsigned long)x : (unsigned long)x;
            } else {
                v = lng ? va_arg(a, unsigned long) : va_arg(a, unsigned);
                if (courte == 1) v = (unsigned short)v; else if (courte) v = (unsigned char)v;
            }
            if (diese && base == 16 && v) prefixe[0] = '0', prefixe[1] = *f == 'X' ? 'X' : 'x';
            if (v || prec) do *--s = (*f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef")[v % base]; while (v /= base);
            if (diese && base == 8 && *s != '0') *--s = '0';
            l = (int)strlen(s);
            if (prec > l) zeros = prec - l;
            int p = (int)strlen(prefixe);
            if (zero && !gauche && prec < 0 && larg > l + p) zeros = larg - l - p;
        }
        int total = l + zeros + (int)strlen(prefixe);
        for (int i = total; !gauche && i < larg; i++) MET(' ');
        for (char *p = prefixe; *p; p++) MET(*p);
        for (int i = 0; i < zeros; i++) MET('0');
        for (int i = 0; i < l; i++) MET(s[i]);
        for (int i = total; gauche && i < larg; i++) MET(' ');
    }
    if (cap) d[n < cap ? n : cap - 1] = 0;
    return (int)n;
#undef MET
}
