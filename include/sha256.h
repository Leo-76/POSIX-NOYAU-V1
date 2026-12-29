/* libmd (-l md) : SHA-256, par le code de crypto/ (pedagogique, non audite) */
#ifndef SHA256_H
#define SHA256_H
#include <crypto.h>

#define SHA256_DIGEST_LENGTH 32
#define SHA256_DIGEST_STRING_LENGTH 65
typedef struct sha256 SHA256_CTX;
void SHA256_Init(SHA256_CTX *);
void SHA256_Update(SHA256_CTX *, const void *, size_t);
void SHA256_Final(unsigned char [SHA256_DIGEST_LENGTH], SHA256_CTX *);
char *SHA256_End(SHA256_CTX *, char *);
char *SHA256_File(const char *, char *);
char *SHA256_Data(const void *, size_t, char *);
#endif
