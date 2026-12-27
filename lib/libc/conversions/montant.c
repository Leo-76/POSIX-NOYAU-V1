/* ---------- strfmon : locale C, sans symbole ni separateur de milliers ---------- */
static ssize_t montant(char *d, size_t cap, const char *f, va_list a)
{
    size_t n = 0;
#define MET(c) do { if (n + 1 >= cap) goto plein; d[n++] = (c); } while (0)
    if (!cap) goto plein;
    while (*f) {
        if (*f != '%') { MET(*f); f++; continue; }
        if (*++f == '%') { MET('%'); f++; continue; }
        int gauche = 0, parentheses = 0;
        for (;; f++) {
            if (*f == '=') { if (!f[1]) goto faux; f++; }
            else if (*f == '^' || *f == '!' || *f == '+') { }
            else if (*f == '(') parentheses = 1;
            else if (*f == '-') gauche = 1;
            else break;
        }
        int largeur = 0, entier = -1, prec = 2;
        while (isdigit((unsigned char)*f)) largeur = largeur * 10 + *f++ - '0';
        if (*f == '#') { f++; entier = 0; while (isdigit((unsigned char)*f)) entier = entier * 10 + *f++ - '0'; }
        if (*f == '.') { f++; prec = 0; while (isdigit((unsigned char)*f)) prec = prec * 10 + *f++ - '0'; }
        if (*f != 'n' && *f != 'i') goto faux;
        f++;
        double v = va_arg(a, double);
        int moins = v < 0;
        if (moins) v = -v;
        if (prec > 40 || entier > 100 || largeur > 500) goto plein;
        char t[400], c[600];
        int l = snprintf(t, sizeof t, "%.*f", prec, v), point = 0, k = 0;
        while (t[point] && t[point] != '.') point++;
        if (moins) c[k++] = parentheses ? '(' : '-';
        else if (entier >= 0) c[k++] = ' ';
        for (int i = point; i < entier; i++) c[k++] = ' ';
        memcpy(c + k, t, l); k += l;
        if (parentheses) c[k++] = moins ? ')' : ' ';
        for (int i = k; !gauche && i < largeur; i++) MET(' ');
        for (int i = 0; i < k; i++) MET(c[i]);
        for (int i = k; gauche && i < largeur; i++) MET(' ');
    }
    d[n] = 0;
    return n;
plein:
    errno = E2BIG;
    return -1;
faux:
    errno = EINVAL;
    return -1;
#undef MET
}
