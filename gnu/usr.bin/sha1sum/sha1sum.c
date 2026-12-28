/* sha1sum [-c liste] [fichier...] : empreinte SHA-1 (controle d'integrite, pas de securite) */
#include <libc.h>

struct sha1 { uint32_t h[5]; uint64_t n; unsigned char bloc[64]; };
static uint32_t tourne(uint32_t x, int r) { return x << r | x >> (32 - r); }
static void sha1_bloc(struct sha1 *s)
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
static void sha1_debut(struct sha1 *s)
{
    s->h[0] = 0x67452301; s->h[1] = 0xefcdab89; s->h[2] = 0x98badcfe; s->h[3] = 0x10325476; s->h[4] = 0xc3d2e1f0;
    s->n = 0;
}
static void sha1_ajoute(struct sha1 *s, const void *d, size_t n)
{
    for (const unsigned char *p = d; n--; ) {
        s->bloc[s->n++ % 64] = *p++;
        if (!(s->n % 64)) sha1_bloc(s);
    }
}
static void sha1_fin(struct sha1 *s, unsigned char r[20])
{
    uint64_t bits = s->n * 8;
    unsigned char un = 0x80, zero = 0, l[8];
    sha1_ajoute(s, &un, 1);
    while (s->n % 64 != 56) sha1_ajoute(s, &zero, 1);
    for (int i = 0; i < 8; i++) l[i] = bits >> (56 - 8 * i);
    sha1_ajoute(s, l, 8);
    for (int i = 0; i < 20; i++) r[i] = s->h[i / 4] >> (24 - 8 * (i % 4));
}
#define ALGO sha1
#define TAILLE 20
#include "../../../usr.bin/somme.h"
