/* sons pour /dev/son : PCM 16 bits, stereo, SON_FREQUENCE echantillons par seconde (lib/libson) */
#ifndef SON_H
#define SON_H
#include <stddef.h>
#include <stdint.h>

#define SON_FREQUENCE 48000

/* ecrit trames paires (gauche, droite) d'un signal en triangle ; *phase relie les blocs successifs */
void son_ton(int16_t *, size_t trames, unsigned hertz, int amplitude, uint32_t *phase);
/* joue tout sur le descripteur, en plusieurs write si besoin ; 0 ou -1 (errno) */
int son_joue(int fd, const int16_t *, size_t trames);
#endif
