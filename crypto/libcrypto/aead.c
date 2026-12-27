/* ChaCha20-Poly1305 (RFC 8439, partie 2.8) */
#include <crypto.h>

static void etiquette(const unsigned char cle[32], const unsigned char nonce[12], const void *aad, size_t na, const unsigned char *d, size_t n, unsigned char t[16])
{
    static const unsigned char zero[16];
    unsigned char bloc[64], l[16]; struct poly1305 p;
    chacha20_bloc(cle, 0, nonce, bloc);
    poly1305_debut(&p, bloc);
    poly1305_ajoute(&p, aad, na); poly1305_ajoute(&p, zero, (16 - na % 16) % 16);
    poly1305_ajoute(&p, d, n); poly1305_ajoute(&p, zero, (16 - n % 16) % 16);
    for (int i = 0; i < 8; i++) { l[i] = (unsigned char)((uint64_t)na >> (8 * i)); l[8 + i] = (unsigned char)((uint64_t)n >> (8 * i)); }
    poly1305_ajoute(&p, l, 16);
    poly1305_fin(&p, t);
    efface_secret(bloc, sizeof bloc);
}
void aead_chiffre(const unsigned char cle[32], const unsigned char nonce[12], const void *aad, size_t na, unsigned char *d, size_t n, unsigned char t[16])
{
    chacha20_xor(cle, 1, nonce, d, n);
    etiquette(cle, nonce, aad, na, d, n, t);
}
int aead_dechiffre(const unsigned char cle[32], const unsigned char nonce[12], const void *aad, size_t na, unsigned char *d, size_t n, const unsigned char t[16])
{
    unsigned char v[16];
    etiquette(cle, nonce, aad, na, d, n, v);
    if (compare_secret(v, t, 16)) return -1;
    chacha20_xor(cle, 1, nonce, d, n);
    return 0;
}
