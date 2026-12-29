static int commence(const char *s, const char *mot) { for (; *mot; s++, mot++) if ((*s | 32) != *mot) return 0; return 1; }
static long double lis(const char *s0, char **fin, int genre)
{
    const struct format *f = &formats[genre];
    const char *s = s0; int neg = 0;
    while (isspace(*s)) s++;
    if (*s == '+' || *s == '-') neg = *s++ == '-';
    long double r = 0;
    if (commence(s, "inf")) { s += commence(s, "infinity") ? 8 : 3; r = __builtin_infl(); goto rendu; }
    if (commence(s, "nan")) {
        s += 3;
        if (*s == '(') { const char *p = s + 1; while (isalnum(*p) || *p == '_') p++; if (*p == ')') s = p + 1; }
        r = __builtin_nanl(""); goto rendu;
    }
    int hexa = s[0] == '0' && (s[1] | 32) == 'x' && (isxdigit(s[2]) || (s[2] == __radix && isxdigit(s[3])));
    if (hexa) s += 2;
    static struct grand num, den;
    num.n = 0; den.n = 1; den.v[0] = 1;
    int point = 0, vus = 0, gardes = 0, colle = 0;
    long echelle = 0;                                       /* puissance de la base (10, ou 16 en hexa) */
    unsigned paquet = 0, poids = 1;
    int max = hexa ? 40 : 11600;
    for (;; s++) {
        if (*s == __radix && !point) { point = 1; continue; }
        if (!(hexa ? isxdigit(*s) : isdigit(*s))) break;
        int c = isdigit(*s) ? *s - '0' : (*s | 32) - 'a' + 10;
        vus = 1;
        if (point) echelle--;
        if (!gardes && !c) continue;
        if (gardes >= max) { echelle++; colle |= c != 0; continue; }
        gardes++;
        paquet = paquet * (hexa ? 16 : 10) + c; poids *= hexa ? 16 : 10;
        if (poids >= (hexa ? 1u << 24 : 100000000u)) mul_add(&num, poids, paquet), paquet = 0, poids = 1;
    }
    if (poids > 1) mul_add(&num, poids, paquet);
    if (!vus) { if (fin) *fin = (char *)s0; return 0; }
    if (colle) { mul_add(&num, hexa ? 16 : 10, 1); echelle--; gardes++; }
    long ex = 0;
    if ((*s | 32) == (hexa ? 'p' : 'e')) {
        const char *p = s + 1; int en = 0;
        if (*p == '+' || *p == '-') en = *p++ == '-';
        if (isdigit(*p)) {
            for (; isdigit(*p); p++) if (ex < 100000000) ex = ex * 10 + *p - '0';
            if (en) ex = -ex;
            s = p;
        }
    }
    if (!num.n) goto rendu;
    int e2 = 0;
    long total;                                             /* ordre de grandeur, pour borner le travail */
    if (hexa) {
        long b = 4 * echelle + ex;
        total = b + bits_de(&num);
        if (total > 17000) { errno = ERANGE; r = __builtin_infl(); goto rendu; }
        if (total < -17000) { errno = ERANGE; goto rendu; }
        e2 = (int)b;
    } else {
        long q = echelle + ex;
        total = q + gardes;
        if (total > 5000) { errno = ERANGE; r = __builtin_infl(); goto rendu; }
        if (total < -5000) { errno = ERANGE; goto rendu; }
        struct grand *g = q >= 0 ? &num : &den;
        for (long k = q >= 0 ? q : -q; k > 0; k -= 9) {
            unsigned p = 1;
            for (int i = 0; i < 9 && i < k; i++) p *= 10;
            mul_add(g, p, 0);
        }
    }
    r = arrondi_fraction(&num, &den, e2, neg, f);
rendu:
    if (fin) *fin = (char *)s;
    return neg ? -r : r;
}
