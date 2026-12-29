/* ---------- scanf ---------- */
struct source { FILE *f; const char *s; int lus; };
static int pris(struct source *x) { int c = x->f ? octet(x->f) : *x->s ? (u8)*x->s++ : EOF; if (c != EOF) x->lus++; return c; }
static void rendu(struct source *x, int c) { if (c == EOF) return; x->lus--; if (x->f) ungetc(c, x->f); else x->s--; }
static int balaye(struct source *x, const char *m, va_list a)
{
    int faits = 0, c;
    for (; *m; m++) {
        if (isspace(*m)) { while (isspace(c = pris(x))) { } rendu(x, c); continue; }
        if (*m != '%' || m[1] == '%') {
            if (*m == '%') { m++; while (isspace(c = pris(x))) { } rendu(x, c); }
            if ((c = pris(x)) != (u8)*m) { rendu(x, c); return c == EOF && !faits ? EOF : faits; }
            continue;
        }
        int tait = 0, larg = 0, taille = 0;
        if (*++m == '*') tait = 1, m++;
        while (isdigit(*m)) larg = larg * 10 + *m++ - '0';
        if (*m == 'h') taille = -1, m++; else if (*m == 'l') taille = 1, m++;
        else if (*m == 'L') taille = 2, m++;
        if (*m == 'n') { if (!tait) *va_arg(a, int *) = x->lus; continue; }
        if (*m != 'c' && *m != '[') { while (isspace(c = pris(x))) { } rendu(x, c); }
        if (*m == 's' || *m == 'c' || *m == '[') {
            char ens[256]; int non = 0;
            if (*m == '[') {
                int k = 0;
                if (*++m == '^') non = 1, m++;
                if (*m == ']') ens[k++] = *m++;
                while (*m && *m != ']') {
                    if (m[1] == '-' && m[2] && m[2] != ']') { for (int y = (u8)*m; y <= (u8)m[2] && k < 255; y++) ens[k++] = (char)y; m += 3; }
                    else if (k < 255) ens[k++] = *m++; else m++;
                }
                ens[k] = 0;
            }
            int type = *m == ']' ? '[' : *m, max = larg ? larg : type == 'c' ? 1 : 0x7fffffff, n = 0;
            char *d = tait ? NULL : va_arg(a, char *);
            while (n < max && (c = pris(x)) != EOF) {
                if ((type == 's' && isspace(c)) || (type == '[' && (!!strchr(ens, c) == non))) { rendu(x, c); break; }
                if (d) { if (taille == 1) ((int *)d)[n] = (u8)c; else d[n] = (char)c; }
                n++;
            }
            if (!n) return c == EOF && !faits ? EOF : faits;
            if (d && type != 'c') { if (taille == 1) ((int *)d)[n] = 0; else d[n] = 0; }
        } else if (strchr("aAeEfFgG", *m)) {
            /* le plus long texte qui peut commencer un nombre, puis strtod doit le prendre en entier */
            char t[512]; int n = 0, hexa = 0, exp = 0, point = 0;
            if (!larg || larg > (int)sizeof t - 1) larg = sizeof t - 1;
            c = pris(x);
            #define PRENDS() (t[n++] = (char)c, c = pris(x))
            if ((c == '+' || c == '-') && n < larg) PRENDS();
            if ((c | 32) == 'i' || (c | 32) == 'n') {
                const char *mot = (c | 32) == 'i' ? "infinity" : "nan";
                while (*mot && n < larg && (c | 32) == *mot) mot++, PRENDS();
            } else {
                if (c == '0' && n < larg) { PRENDS(); if ((c | 32) == 'x' && n < larg) hexa = 1, PRENDS(); }
                while (n < larg) {
                    if (hexa ? isxdigit(c) : isdigit(c)) { }
                    else if (c == __radix && !point && !exp) point = 1;
                    else if ((c | 32) == (hexa ? 'p' : 'e') && !exp && n) {
                        exp = 1; hexa = 0; PRENDS();
                        if ((c == '+' || c == '-') && n < larg) PRENDS();
                        continue;
                    } else break;
                    PRENDS();
                }
            }
            #undef PRENDS
            rendu(x, c);
            if (!n) return c == EOF && !faits ? EOF : faits;
            t[n] = 0;
            char *fin;
            int e = errno;
            if (taille == 2) { long double v = strtold(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, long double *) = v; }
            else if (taille == 1) { double v = strtod(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, double *) = v; }
            else { float v = strtof(t, &fin); if (*fin) return faits; if (!tait) *va_arg(a, float *) = v; }
            errno = e;
        } else {
            int base = *m == 'x' || *m == 'X' ? 16 : *m == 'o' ? 8 : *m == 'i' ? 0 : 10, neg = 0, n = 0;
            if (!larg) larg = 63;
            unsigned long v = 0;
            c = pris(x);
            if ((c == '-' || c == '+') && larg) neg = c == '-', c = pris(x), larg--;
            if (c == '0' && (base == 0 || base == 16)) {
                n++; larg--; c = pris(x);
                if (c == 'x' || c == 'X') base = 16, c = pris(x), larg--;
                else if (!base) base = 8;
            }
            if (!base) base = 10;
            for (; larg > 0; larg--, c = pris(x), n++) {
                int k = isdigit(c) ? c - '0' : isalpha(c) ? (c | 32) - 'a' + 10 : 99;
                if (k >= base) break;
                v = v * base + k;
            }
            rendu(x, c);
            if (!n) return c == EOF && !faits ? EOF : faits;
            if (neg) v = -v;
            if (!tait) {
                if (taille > 0) *va_arg(a, long *) = (long)v;
                else if (taille < 0) *va_arg(a, short *) = (short)v;
                else *va_arg(a, int *) = (int)v;
            }
        }
        if (!tait) faits++;
    }
    return faits;
}
