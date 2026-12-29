/* libmd (-l md) : SHA-1, pour le controle d'integrite seulement, pas pour la securite */
#ifndef SHA_H
#define SHA_H
#include <libc.h>

#define SHA_DIGEST_LENGTH 20
#define SHA_DIGEST_STRING_LENGTH 41
typedef struct sha1 { uint32_t h[5]; uint64_t n; unsigned char bloc[64]; } SHA_CTX;
#define SHA1_CTX SHA_CTX
void SHA1_Init(SHA_CTX *);
void SHA1_Update(SHA_CTX *, const void *, size_t);
void SHA1_Final(unsigned char [SHA_DIGEST_LENGTH], SHA_CTX *);
char *SHA1_End(SHA_CTX *, char *);
char *SHA1_File(const char *, char *);
char *SHA1_Data(const void *, size_t, char *);
#endif
