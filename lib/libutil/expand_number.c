#include <libutil.h>

static int chiffre(int c)
{
    if (isdigit(c)) return c - '0';
    c |= 32;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;
}

/* decimal, octal (0...) ou hexadecimal (0x...) ; en hexadecimal, b et e sont des chiffres */
int expand_number(const char *texte, uint64_t *nombre)
{
    static const char unites[] = "kmgtpe";
    const char *p = texte;
    int base = 10, lus = 0, deborde = 0, decalage = 0;
    uint64_t n = 0;
    while (isspace(*p)) p++;
    if (*p == '+') p++;
    if (p[0] == '0' && (p[1] | 32) == 'x' && chiffre((u8)p[2]) < 16) base = 16, p += 2;
    else if (p[0] == '0') base = 8;
    for (; chiffre((u8)*p) < base; p++, lus++) {
        unsigned d = chiffre((u8)*p);
        if (n > (UINT64_MAX - d) / base) deborde = 1;
        else n = n * base + d;
    }
    if (!lus) goto incorrect;
    if (*p && (*p | 32) != 'b') {
        const char *u = strchr(unites, *p | 32);
        if (!u) goto incorrect;
        decalage = 10 * (int)(u - unites + 1);
        p++;
    }
    if ((*p | 32) == 'b') p++;
    if (*p) goto incorrect;
    if (deborde || n > UINT64_MAX >> decalage) { errno = ERANGE; return -1; }
    *nombre = n << decalage;
    return 0;
incorrect:
    errno = EINVAL;
    return -1;
}
