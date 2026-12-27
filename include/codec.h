/* codages et sommes (lib/libcodec) */
#ifndef CODEC_H
#define CODEC_H
#include <stddef.h>
#include <stdint.h>

/* place necessaire pour coder n octets, zero final compris */
#define BASE64_PLACE(n) (((n) + 2) / 3 * 4 + 1)
#define HEXA_PLACE(n)   ((n) * 2 + 1)

size_t base64_code(const void *, size_t n, char *texte);          /* rend la longueur du texte */
long base64_decode(const char *texte, size_t n, void *sortie);    /* octets ecrits, ou -1 si incorrect */
size_t hexa_code(const void *, size_t n, char *texte);
long hexa_decode(const char *texte, size_t n, void *sortie);      /* -1 si incorrect */
uint32_t crc32_ajoute(uint32_t crc, const void *, size_t n);      /* CRC-32 (polynome 0xEDB88320) ; commencer a 0 */
#endif
