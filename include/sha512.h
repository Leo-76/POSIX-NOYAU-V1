/* libmd (-l md) : SHA-512, par le code de crypto/ (pedagogique, non audite) */
#ifndef SHA512_H
#define SHA512_H
#include <crypto.h>

#define SHA512_DIGEST_LENGTH 64
#define SHA512_DIGEST_STRING_LENGTH 129
typedef struct sha512 SHA512_CTX;
void SHA512_Init(SHA512_CTX *);
void SHA512_Update(SHA512_CTX *, const void *, size_t);
void SHA512_Final(unsigned char [SHA512_DIGEST_LENGTH], SHA512_CTX *);
char *SHA512_End(SHA512_CTX *, char *);
char *SHA512_File(const char *, char *);
char *SHA512_Data(const void *, size_t, char *);
#endif
