/* Poly1305 (RFC 8439), en cinq chiffres de 26 bits */
#include <crypto.h>
#include <string.h>

static uint32_t le32(const unsigned char *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

void poly1305_debut(struct poly1305 *p, const unsigned char cle[32])
{
    p->r[0] = le32(cle) & 0x3ffffff;
    p->r[1] = (le32(cle + 3) >> 2) & 0x3ffff03;
    p->r[2] = (le32(cle + 6) >> 4) & 0x3ffc0ff;
    p->r[3] = (le32(cle + 9) >> 6) & 0x3f03fff;
    p->r[4] = (le32(cle + 12) >> 8) & 0x00fffff;
    for (int i = 0; i < 4; i++) p->s[i] = le32(cle + 16 + 4 * i);
    memset(p->h, 0, sizeof p->h); p->n = 0;
}
/* h = (h + bloc) * r modulo 2^130 - 5 */
static void absorbe(struct poly1305 *p, const unsigned char *b, uint32_t haut)
{
    uint64_t d[5], c = 0;
    p->h[0] += le32(b) & 0x3ffffff;
    p->h[1] += (le32(b + 3) >> 2) & 0x3ffffff;
    p->h[2] += (le32(b + 6) >> 4) & 0x3ffffff;
    p->h[3] += (le32(b + 9) >> 6) & 0x3ffffff;
    p->h[4] += (le32(b + 12) >> 8) | haut;
    for (int i = 0; i < 5; i++) {
        d[i] = 0;
        for (int j = 0; j < 5; j++) d[i] += (uint64_t)p->h[j] * (j <= i ? p->r[i - j] : 5 * p->r[5 + i - j]);
    }
    for (int i = 0; i < 5; i++) { d[i] += c; p->h[i] = d[i] & 0x3ffffff; c = d[i] >> 26; }
    c = p->h[0] + c * 5; p->h[0] = c & 0x3ffffff; p->h[1] += (uint32_t)(c >> 26);
}
void poly1305_ajoute(struct poly1305 *p, const void *d, size_t n)
{
    const unsigned char *o = d;
    while (n--) { p->bloc[p->n++] = *o++; if (p->n == 16) { absorbe(p, p->bloc, 1 << 24); p->n = 0; } }
}
void poly1305_fin(struct poly1305 *p, unsigned char t[16])
{
    if (p->n) {                                  /* dernier bloc incomplet */
        p->bloc[p->n] = 1; memset(p->bloc + p->n + 1, 0, 15 - p->n);
        absorbe(p, p->bloc, 0);
    }
    uint32_t c = 0, g[5];
    for (int i = 1; i < 5; i++) { p->h[i] += c; c = p->h[i] >> 26; p->h[i] &= 0x3ffffff; }
    p->h[0] += c * 5; c = p->h[0] >> 26; p->h[0] &= 0x3ffffff; p->h[1] += c;
    c = 5;                                        /* g = h - p, si h >= p */
    for (int i = 0; i < 5; i++) { g[i] = p->h[i] + c; c = g[i] >> 26; g[i] &= 0x3ffffff; }
    uint32_t masque = 0 - c;
    for (int i = 0; i < 5; i++) p->h[i] = (p->h[i] & ~masque) | (g[i] & masque);
    uint32_t m[4] = { p->h[0] | p->h[1] << 26, p->h[1] >> 6 | p->h[2] << 20, p->h[2] >> 12 | p->h[3] << 14, p->h[3] >> 18 | p->h[4] << 8 };
    uint64_t f = 0;
    for (int i = 0; i < 4; i++) {
        f += (uint64_t)m[i] + p->s[i];
        for (int k = 0; k < 4; k++) t[4 * i + k] = (unsigned char)(f >> (8 * k));
        f >>= 32;
    }
    efface_secret(p, sizeof *p);
}
