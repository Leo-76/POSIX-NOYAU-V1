/* manipulation des secrets */
#include <crypto.h>

int compare_secret(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b; unsigned char d = 0;
    for (size_t i = 0; i < n; i++) d |= x[i] ^ y[i];
    return d != 0;
}
void efface_secret(void *p, size_t n)
{
    volatile unsigned char *v = p;
    while (n--) *v++ = 0;
}
