/* signal en triangle calcule avec des entiers */
#include <son.h>

void son_ton(int16_t *s, size_t trames, unsigned hertz, int amplitude, uint32_t *phase)
{
    /* la phase couvre une periode sur 32 bits */
    uint32_t pas = (uint32_t)(((uint64_t)hertz << 32) / SON_FREQUENCE);
    for (size_t i = 0; i < trames; i++, *phase += pas) {
        int32_t x = (int32_t)(*phase >> 16);               /* 0 a 65535 */
        int32_t t = x < 32768 ? 2 * x - 32768 : 98303 - 2 * x;   /* -32768 a 32767 */
        s[2 * i] = s[2 * i + 1] = (int16_t)(t * amplitude / 32768);
    }
}
