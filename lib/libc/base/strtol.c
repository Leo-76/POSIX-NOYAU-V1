/* partie commune des strto* : rend la valeur absolue, "trop" si elle depasse 64 bits */
static unsigned long lit_entier(const char *s, char **fin, int base, int *neg, int *trop)
{
    const char *debut = s;
    unsigned long v = 0;
    int vu = 0;
    *neg = *trop = 0;
    if (fin) *fin = (char *)debut;
    if (base < 0 || base == 1 || base > 36) { errno = EINVAL; return 0; }
    while (isspace(*s)) s++;
    if (*s == '-' || *s == '+') *neg = *s++ == '-';
    if ((!base || base == 16) && *s == '0' && (s[1] | 32) == 'x' && isxdigit(s[2])) s += 2, base = 16;
    else if ((!base || base == 2) && *s == '0' && (s[1] | 32) == 'b' && (s[2] == '0' || s[2] == '1')) s += 2, base = 2;
    if (!base) base = *s == '0' ? 8 : 10;
    for (;; s++, vu = 1) {
        int c = isdigit(*s) ? *s - '0' : isalpha(*s) ? (*s | 32) - 'a' + 10 : 99;
        if (c >= base) break;
        if (__builtin_umull_overflow(v, base, &v) || __builtin_uaddl_overflow(v, c, &v)) *trop = 1;
    }
    if (fin && vu) *fin = (char *)s;
    return v;
}
long strtol(const char *s, char **fin, int base)
{
    int neg, trop;
    unsigned long v = lit_entier(s, fin, base, &neg, &trop);
    if (trop || v > (neg ? 1UL << 63 : ~0UL >> 1)) { errno = ERANGE; return neg ? (long)(1UL << 63) : (long)(~0UL >> 1); }
    return neg ? (long)(0 - v) : (long)v;
}
