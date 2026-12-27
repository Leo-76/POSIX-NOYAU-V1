/* CRC-32 bit a bit, polynome reflechi 0xEDB88320 */
#include <codec.h>

uint32_t crc32_ajoute(uint32_t crc, const void *source, size_t n)
{
    const unsigned char *s = source;
    crc = ~crc;
    while (n--) {
        crc ^= *s++;
        for (int k = 0; k < 8; k++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return ~crc;
}
