/* primitives ecrites pour ce systeme, a but pedagogique : non auditees */
#ifndef CRYPTO_H
#define CRYPTO_H
#include <stddef.h>
#include <stdint.h>

#define SHA256_TAILLE 32
#define SHA512_TAILLE 64
struct sha256 { uint32_t h[8]; uint64_t n; unsigned char bloc[64]; };
struct sha512 { uint64_t h[8]; uint64_t n; unsigned char bloc[128]; };
struct hmac256 { struct sha256 dedans, dehors; };
struct poly1305 { uint32_t r[5], h[5], s[4]; unsigned char bloc[16]; size_t n; };

void sha256_debut(struct sha256 *);
void sha256_ajoute(struct sha256 *, const void *, size_t);
void sha256_fin(struct sha256 *, unsigned char [SHA256_TAILLE]);
void sha512_debut(struct sha512 *);
void sha512_ajoute(struct sha512 *, const void *, size_t);
void sha512_fin(struct sha512 *, unsigned char [SHA512_TAILLE]);
void hmac256_debut(struct hmac256 *, const void *, size_t);
void hmac256_ajoute(struct hmac256 *, const void *, size_t);
void hmac256_fin(struct hmac256 *, unsigned char [SHA256_TAILLE]);
void hmac512(const void *, size_t, const void *, size_t, unsigned char [SHA512_TAILLE]);
void pbkdf2_sha256(const void *, size_t, const void *, size_t, uint32_t, unsigned char *, size_t);
void chacha20_bloc(const unsigned char [32], uint32_t, const unsigned char [12], unsigned char [64]);
void chacha20_xor(const unsigned char [32], uint32_t, const unsigned char [12], unsigned char *, size_t);
void poly1305_debut(struct poly1305 *, const unsigned char [32]);
void poly1305_ajoute(struct poly1305 *, const void *, size_t);
void poly1305_fin(struct poly1305 *, unsigned char [16]);
/* chiffrement authentifie ChaCha20-Poly1305 (RFC 8439), sur place */
void aead_chiffre(const unsigned char [32], const unsigned char [12], const void *, size_t, unsigned char *, size_t, unsigned char [16]);
/* 0 si l'etiquette est juste ; sinon -1, et les donnees ne sont pas dechiffrees */
int aead_dechiffre(const unsigned char [32], const unsigned char [12], const void *, size_t, unsigned char *, size_t, const unsigned char [16]);
/* courbe 25519 : echange de cles (RFC 7748) et signature (RFC 8032) ; verifie rend 0 si la signature est juste */
void x25519(unsigned char [32], const unsigned char [32], const unsigned char [32]);
void ed25519_publique(unsigned char [32], const unsigned char [32]);
void ed25519_signe(unsigned char [64], const void *, size_t, const unsigned char [32]);
int ed25519_verifie(const unsigned char [64], const void *, size_t, const unsigned char [32]);
/* comparaison dont la duree ne depend pas du contenu : 0 si egaux */
int compare_secret(const void *, const void *, size_t);
void efface_secret(void *, size_t);
#endif
