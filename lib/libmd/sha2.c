/* SHA-256 et SHA-512 : noms de libmd sur les fonctions de crypto/libcrypto */
#include <sha256.h>
#include <sha512.h>
#include "commun.h"

void SHA256_Init(SHA256_CTX *c) { sha256_debut(c); }
void SHA256_Update(SHA256_CTX *c, const void *d, size_t n) { sha256_ajoute(c, d, n); }
void SHA256_Final(unsigned char r[SHA256_DIGEST_LENGTH], SHA256_CTX *c) { sha256_fin(c, r); }
FORMES(SHA256_CTX, SHA256_DIGEST_LENGTH, SHA256_Init, SHA256_Update, SHA256_Final, SHA256_End, SHA256_File, SHA256_Data)

void SHA512_Init(SHA512_CTX *c) { sha512_debut(c); }
void SHA512_Update(SHA512_CTX *c, const void *d, size_t n) { sha512_ajoute(c, d, n); }
void SHA512_Final(unsigned char r[SHA512_DIGEST_LENGTH], SHA512_CTX *c) { sha512_fin(c, r); }
FORMES(SHA512_CTX, SHA512_DIGEST_LENGTH, SHA512_Init, SHA512_Update, SHA512_Final, SHA512_End, SHA512_File, SHA512_Data)
