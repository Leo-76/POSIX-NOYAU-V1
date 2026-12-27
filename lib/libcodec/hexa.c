/* hexadecimal : deux chiffres par octet */
#include <codec.h>

size_t hexa_code(const void *source, size_t n, char *t)
{
    const unsigned char *s = source;
    for (size_t i = 0; i < n; i++) {
        t[2 * i] = "0123456789abcdef"[s[i] >> 4];
        t[2 * i + 1] = "0123456789abcdef"[s[i] & 15];
    }
    t[2 * n] = 0;
    return 2 * n;
}

static int chiffre(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

long hexa_decode(const char *t, size_t n, void *sortie)
{
    unsigned char *s = sortie;
    if (n % 2) return -1;
    for (size_t i = 0; i < n; i += 2) {
        int h = chiffre(t[i]), b = chiffre(t[i + 1]);
        if (h < 0 || b < 0) return -1;
        s[i / 2] = (unsigned char)(h << 4 | b);
    }
    return (long)(n / 2);
}
