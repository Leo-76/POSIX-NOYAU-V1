/* MD5 (RFC 1321) */
#include <md5.h>
#include <math.h>
#include "commun.h"

static void md5_bloc(MD5_CTX *s)
{
    static uint32_t k[64];
    static const unsigned char tours[4][4] = { { 7, 12, 17, 22 }, { 5, 9, 14, 20 }, { 4, 11, 16, 23 }, { 6, 10, 15, 21 } };
    if (!k[0]) for (int i = 0; i < 64; i++) k[i] = (uint32_t)floor(fabs(sin(i + 1.0)) * 4294967296.0);
    uint32_t m[16], a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3];
    memcpy(m, s->bloc, 64);
    for (int i = 0; i < 64; i++) {
        uint32_t f; int g;
        if (i < 16) f = (b & c) | (~b & d), g = i;
        else if (i < 32) f = (d & b) | (~d & c), g = (5 * i + 1) % 16;
        else if (i < 48) f = b ^ c ^ d, g = (3 * i + 5) % 16;
        else f = c ^ (b | ~d), g = 7 * i % 16;
        f += a + k[i] + m[g];
        int r = tours[i / 16][i % 4];
        a = d; d = c; c = b;
        b += f << r | f >> (32 - r);
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d;
}
void MD5Init(MD5_CTX *s)
{
    s->h[0] = 0x67452301; s->h[1] = 0xefcdab89; s->h[2] = 0x98badcfe; s->h[3] = 0x10325476;
    s->n = 0;
}
void MD5Update(MD5_CTX *s, const void *d, size_t n)
{
    for (const unsigned char *p = d; n--; ) {
        s->bloc[s->n++ % 64] = *p++;
        if (!(s->n % 64)) md5_bloc(s);
    }
}
void MD5Final(unsigned char r[MD5_DIGEST_LENGTH], MD5_CTX *s)
{
    uint64_t bits = s->n * 8;
    unsigned char un = 0x80, zero = 0, l[8];
    MD5Update(s, &un, 1);
    while (s->n % 64 != 56) MD5Update(s, &zero, 1);
    for (int i = 0; i < 8; i++) l[i] = bits >> (8 * i);
    MD5Update(s, l, 8);
    for (int i = 0; i < 16; i++) r[i] = s->h[i / 4] >> (8 * (i % 4));
}
FORMES(MD5_CTX, MD5_DIGEST_LENGTH, MD5Init, MD5Update, MD5Final, MD5End, MD5File, MD5Data)
