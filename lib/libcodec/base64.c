/* base64 (alphabet A-Z a-z 0-9 + /, bourrage par =) */
#include <codec.h>
#include <string.h>

static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t base64_code(const void *source, size_t n, char *t)
{
    const unsigned char *s = source;
    size_t k = 0;
    for (size_t i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)s[i] << 16;
        if (i + 1 < n) v |= (uint32_t)s[i + 1] << 8;
        if (i + 2 < n) v |= s[i + 2];
        t[k++] = alphabet[v >> 18];
        t[k++] = alphabet[v >> 12 & 63];
        t[k++] = i + 1 < n ? alphabet[v >> 6 & 63] : '=';
        t[k++] = i + 2 < n ? alphabet[v & 63] : '=';
    }
    t[k] = 0;
    return k;
}

static int valeur(char c)
{
    const char *p = c ? strchr(alphabet, c) : NULL;
    return p ? (int)(p - alphabet) : -1;
}

long base64_decode(const char *t, size_t n, void *sortie)
{
    unsigned char *s = sortie;
    long k = 0;
    if (n % 4) return -1;
    for (size_t i = 0; i < n; i += 4) {
        /* le bourrage ne vient qu'a la fin du dernier groupe */
        int bourre = 0;
        if (i + 4 == n && t[i + 3] == '=') bourre = t[i + 2] == '=' ? 2 : 1;
        uint32_t v = 0;
        for (int j = 0; j < 4; j++) {
            int c = j >= 4 - bourre ? 0 : valeur(t[i + j]);
            if (c < 0) return -1;
            v = v << 6 | (uint32_t)c;
        }
        /* les bits caches par le bourrage doivent etre nuls */
        if ((bourre == 1 && (v & 0xff)) || (bourre == 2 && (v & 0xffff))) return -1;
        s[k++] = v >> 16;
        if (bourre < 2) s[k++] = v >> 8;
        if (!bourre) s[k++] = v;
    }
    return k;
}
