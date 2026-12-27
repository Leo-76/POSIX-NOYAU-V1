/* HMAC (RFC 2104) avec SHA-256 et SHA-512 */
#include <crypto.h>
#include <string.h>

void hmac256_debut(struct hmac256 *h, const void *cle, size_t n)
{
    unsigned char k[64] = { 0 }, p[64];
    if (n > 64) { struct sha256 s; sha256_debut(&s); sha256_ajoute(&s, cle, n); sha256_fin(&s, k); }
    else memcpy(k, cle, n);
    for (int i = 0; i < 64; i++) p[i] = k[i] ^ 0x36;
    sha256_debut(&h->dedans); sha256_ajoute(&h->dedans, p, 64);
    for (int i = 0; i < 64; i++) p[i] = k[i] ^ 0x5c;
    sha256_debut(&h->dehors); sha256_ajoute(&h->dehors, p, 64);
    efface_secret(k, sizeof k); efface_secret(p, sizeof p);
}
void hmac256_ajoute(struct hmac256 *h, const void *d, size_t n) { sha256_ajoute(&h->dedans, d, n); }
void hmac256_fin(struct hmac256 *h, unsigned char r[SHA256_TAILLE])
{
    unsigned char m[SHA256_TAILLE];
    sha256_fin(&h->dedans, m);
    sha256_ajoute(&h->dehors, m, sizeof m); sha256_fin(&h->dehors, r);
}
void hmac512(const void *cle, size_t n, const void *d, size_t l, unsigned char r[SHA512_TAILLE])
{
    unsigned char k[128] = { 0 }, p[128], m[SHA512_TAILLE]; struct sha512 s;
    if (n > 128) { sha512_debut(&s); sha512_ajoute(&s, cle, n); sha512_fin(&s, k); }
    else memcpy(k, cle, n);
    for (int i = 0; i < 128; i++) p[i] = k[i] ^ 0x36;
    sha512_debut(&s); sha512_ajoute(&s, p, 128); sha512_ajoute(&s, d, l); sha512_fin(&s, m);
    for (int i = 0; i < 128; i++) p[i] = k[i] ^ 0x5c;
    sha512_debut(&s); sha512_ajoute(&s, p, 128); sha512_ajoute(&s, m, sizeof m); sha512_fin(&s, r);
    efface_secret(k, sizeof k); efface_secret(p, sizeof p);
}
