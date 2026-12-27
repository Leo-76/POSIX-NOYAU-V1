/* ChaCha20 (RFC 8439) */
#include <crypto.h>

#define R(x, n) ((x) << (n) | (x) >> (32 - (n)))
#define QUART(a, b, c, d) (a += b, d = R(d ^ a, 16), c += d, b = R(b ^ c, 12), a += b, d = R(d ^ a, 8), c += d, b = R(b ^ c, 7))
static uint32_t le32(const unsigned char *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

void chacha20_bloc(const unsigned char cle[32], uint32_t compteur, const unsigned char nonce[12], unsigned char r[64])
{
    uint32_t e[16] = { 0x61707865, 0x3320646e, 0x79622d32, 0x6b206574 }, x[16];
    for (int i = 0; i < 8; i++) e[4 + i] = le32(cle + 4 * i);
    e[12] = compteur;
    for (int i = 0; i < 3; i++) e[13 + i] = le32(nonce + 4 * i);
    for (int i = 0; i < 16; i++) x[i] = e[i];
    for (int i = 0; i < 10; i++) {
        QUART(x[0], x[4], x[8], x[12]); QUART(x[1], x[5], x[9], x[13]); QUART(x[2], x[6], x[10], x[14]); QUART(x[3], x[7], x[11], x[15]);
        QUART(x[0], x[5], x[10], x[15]); QUART(x[1], x[6], x[11], x[12]); QUART(x[2], x[7], x[8], x[13]); QUART(x[3], x[4], x[9], x[14]);
    }
    for (int i = 0; i < 64; i++) r[i] = (unsigned char)((x[i / 4] + e[i / 4]) >> (8 * (i % 4)));
}
void chacha20_xor(const unsigned char cle[32], uint32_t compteur, const unsigned char nonce[12], unsigned char *d, size_t n)
{
    unsigned char b[64];
    for (size_t i = 0; i < n; i++) {
        if (!(i % 64)) chacha20_bloc(cle, compteur++, nonce, b);
        d[i] ^= b[i % 64];
    }
    efface_secret(b, sizeof b);
}
