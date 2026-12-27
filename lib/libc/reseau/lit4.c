const struct in6_addr in6addr_any = IN6ADDR_ANY_INIT, in6addr_loopback = IN6ADDR_LOOPBACK_INIT;

/* a.b.c.d ; "souple" admet aussi les formes courtes, l'octal et l'hexadecimal */
static int lit4(const char *s, unsigned char *r, int souple)
{
    unsigned long v[4];
    int n = 0;
    for (;;) {
        char *f;
        if (!isdigit(*s)) return 0;
        if (!souple && *s == '0' && isdigit(s[1])) return 0;
        v[n] = strtoul(s, &f, souple ? 0 : 10);
        s = f; n++;
        if (*s != '.' || n == 4) break;
        s++;
    }
    if (*s || (!souple && n != 4)) return 0;
    for (int i = 0; i < n - 1; i++) if (v[i] > 255) return 0;
    unsigned long dernier = v[n - 1];
    if (n > 1 && dernier >> (8 * (5 - n))) return 0;
    if (dernier > 0xffffffffUL) return 0;
    unsigned a = dernier;
    for (int i = 0; i < n - 1; i++) a |= (unsigned)v[i] << (24 - 8 * i);
    a = htonl(a);
    memcpy(r, &a, 4);
    return 1;
}
