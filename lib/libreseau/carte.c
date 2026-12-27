/* ouverture de la carte, lecture des trames, outils d'adresses */
#include "commun.h"

int ip_lit(const char *s, uint8_t ip[4])
{
    for (int i = 0; i < 4; i++) {
        int v = 0, n = 0;
        while (isdigit((unsigned char)*s) && n < 4) v = v * 10 + *s++ - '0', n++;
        if (!n || v > 255 || *s != (i < 3 ? '.' : 0)) return -1;
        s += i < 3;
        ip[i] = v;
    }
    return 0;
}

uint16_t somme_internet(const void *p, size_t n)
{
    const uint8_t *o = p;
    uint32_t s = 0;
    for (size_t i = 0; i + 1 < n; i += 2) s += mot_lit(o + i);
    if (n & 1) s += (unsigned)o[n - 1] << 8;
    while (s >> 16) s = (s & 0xffff) + (s >> 16);
    return (uint16_t)~s;
}

int carte_ouvre(struct carte *c, const uint8_t ip[4])
{
    c->fd = open("/dev/reseau", O_RDWR);
    if (c->fd < 0) return -1;
    if (syscall(SYS_ioctl, c->fd, RESEAU_MAC, (long)c->mac)) { close(c->fd); return -1; }
    memcpy(c->ip, ip, 4);
    return 0;
}
void carte_ferme(struct carte *c) { close(c->fd); }

long trame_attend(struct carte *c, uint8_t *trame, long limite)
{
    for (;;) {
        long n = read(c->fd, trame, TRAME_MAX);
        if (n) return n > 0 ? n : 0;
        if (maintenant_ms() >= limite) return 0;
        struct timespec pause = { 0, 1000000 };
        nanosleep(&pause, NULL);
    }
}
