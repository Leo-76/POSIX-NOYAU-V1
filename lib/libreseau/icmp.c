/* IPv4 sans options ni fragments, et ICMP demande et reponse d'echo */
#include "commun.h"

#define IP 20
#define ICMP 8
#define DONNEES 32

int icmp_echo(struct carte *c, const uint8_t ip[4], const uint8_t mac[6], uint16_t id, uint16_t rang, int delai)
{
    uint8_t t[TRAME_MAX] = { 0 };
    uint8_t *p = t + ETH, *m = p + IP;
    memcpy(t, mac, 6); memcpy(t + 6, c->mac, 6); mot_pose(t + 12, 0x0800);
    p[0] = 0x45; mot_pose(p + 2, IP + ICMP + DONNEES); mot_pose(p + 4, rang); p[8] = 64; p[9] = 1;
    memcpy(p + 12, c->ip, 4); memcpy(p + 16, ip, 4);
    mot_pose(p + 10, somme_internet(p, IP));
    m[0] = 8; mot_pose(m + 4, id); mot_pose(m + 6, rang);
    for (int i = 0; i < DONNEES; i++) m[ICMP + i] = i;
    mot_pose(m + 2, somme_internet(m, ICMP + DONNEES));
    long debut = maintenant_ms(), n;
    if (write(c->fd, t, ETH + IP + ICMP + DONNEES) < 0) return -1;
    while ((n = trame_attend(c, t, debut + delai))) {
        arp_repond(c, t, n);
        if (n < ETH + IP + ICMP || mot_lit(t + 12) != 0x0800 || (p[0] >> 4) != 4 || p[9] != 1) continue;
        long e = (p[0] & 15) * 4, total = mot_lit(p + 2);
        if (e < IP || total < e + ICMP || total > n - ETH || memcmp(p + 12, ip, 4) || memcmp(p + 16, c->ip, 4)) continue;
        const uint8_t *r = p + e;
        if (r[0] || mot_lit(r + 4) != id || mot_lit(r + 6) != rang || somme_internet(r, total - e)) continue;
        return (int)(maintenant_ms() - debut);
    }
    return -1;
}
