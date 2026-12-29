/* libmd (-l md) : MD5, pour le controle d'integrite seulement, pas pour la securite */
#ifndef MD5_H
#define MD5_H
#include <libc.h>

#define MD5_DIGEST_LENGTH 16
#define MD5_DIGEST_STRING_LENGTH 33
typedef struct md5 { uint32_t h[4]; uint64_t n; unsigned char bloc[64]; } MD5_CTX;
void MD5Init(MD5_CTX *);
void MD5Update(MD5_CTX *, const void *, size_t);
void MD5Final(unsigned char [MD5_DIGEST_LENGTH], MD5_CTX *);
/* en hexadecimal ; si le tampon est NULL, il est alloue */
char *MD5End(MD5_CTX *, char *);
char *MD5File(const char *, char *);
char *MD5Data(const void *, size_t, char *);
#endif
