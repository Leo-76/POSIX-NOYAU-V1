/* SHA-1 (FIPS 180-4) */
#include <sha.h>
#include "commun.h"

static uint32_t tourne(uint32_t x, int r) { return x << r | x >> (32 - r); }
static void sha1_bloc(SHA_CTX *s)
{
    uint32_t w[80], a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)s->bloc[4 * i] << 24 | s->bloc[4 * i + 1] << 16 | s->bloc[4 * i + 2] << 8 | s->bloc[4 * i + 3];
    for (int i = 16; i < 80; i++) w[i] = tourne(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) f = (b & c) | (~b & d), k = 0x5a827999;
        else if (i < 40) f = b ^ c ^ d, k = 0x6ed9eba1;
        else if (i < 60) f = (b & c) | (b & d) | (c & d), k = 0x8f1bbcdc;
        else f = b ^ c ^ d, k = 0xca62c1d6;
        uint32_t t = tourne(a, 5) + f + e + k + w[i];
        e = d; d = c; c = tourne(b, 30); b = a; a = t;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e;
}
void SHA1_Init(SHA_CTX *s)
{
    s->h[0] = 0x67452301; s->h[1] = 0xefcdab89; s->h[2] = 0x98badcfe; s->h[3] = 0x10325476; s->h[4] = 0xc3d2e1f0;
    s->n = 0;
}
void SHA1_Update(SHA_CTX *s, const void *d, size_t n)
{
    for (const unsigned char *p = d; n--; ) {
        s->bloc[s->n++ % 64] = *p++;
        if (!(s->n % 64)) sha1_bloc(s);
    }
}
void SHA1_Final(unsigned char r[SHA_DIGEST_LENGTH], SHA_CTX *s)
{
    uint64_t bits = s->n * 8;
    unsigned char un = 0x80, zero = 0, l[8];
    SHA1_Update(s, &un, 1);
    while (s->n % 64 != 56) SHA1_Update(s, &zero, 1);
    for (int i = 0; i < 8; i++) l[i] = bits >> (56 - 8 * i);
    SHA1_Update(s, l, 8);
    for (int i = 0; i < 20; i++) r[i] = s->h[i / 4] >> (24 - 8 * (i % 4));
}
FORMES(SHA_CTX, SHA_DIGEST_LENGTH, SHA1_Init, SHA1_Update, SHA1_Final, SHA1_End, SHA1_File, SHA1_Data)
