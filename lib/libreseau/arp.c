/* ARP : trouver l'adresse Ethernet d'un voisin, et donner la notre */
#include "commun.h"

#define ARP_TAILLE (ETH + 28)

static void arp_ecrit(struct carte *c, int operation, const uint8_t *vers_mac, const uint8_t *cible_mac, const uint8_t *cible_ip)
{
    uint8_t t[ARP_TAILLE] = { 0 };
    memcpy(t, vers_mac, 6); memcpy(t + 6, c->mac, 6); mot_pose(t + 12, 0x0806);
    uint8_t *a = t + ETH;
    mot_pose(a, 1); mot_pose(a + 2, 0x0800); a[4] = 6; a[5] = 4; mot_pose(a + 6, operation);
    memcpy(a + 8, c->mac, 6); memcpy(a + 14, c->ip, 4);
    memcpy(a + 18, cible_mac, 6); memcpy(a + 24, cible_ip, 4);
    write(c->fd, t, sizeof t);
}

static int arp_genre(const uint8_t *t, long n)
{
    const uint8_t *a = t + ETH;
    if (n < ARP_TAILLE || mot_lit(t + 12) != 0x0806 || mot_lit(a) != 1 || mot_lit(a + 2) != 0x0800 || a[4] != 6 || a[5] != 4) return 0;
    return (int)mot_lit(a + 6);
}

void arp_repond(struct carte *c, const uint8_t *t, long n)
{
    if (arp_genre(t, n) == 1 && !memcmp(t + ETH + 24, c->ip, 4)) arp_ecrit(c, 2, t + ETH + 8, t + ETH + 8, t + ETH + 14);
}

int arp_resout(struct carte *c, const uint8_t ip[4], uint8_t mac[6], int delai)
{
    static const uint8_t tous[6] = { 255, 255, 255, 255, 255, 255 }, aucun[6];
    uint8_t t[TRAME_MAX];
    long limite = maintenant_ms() + delai, n;
    arp_ecrit(c, 1, tous, aucun, ip);
    while ((n = trame_attend(c, t, limite))) {
        arp_repond(c, t, n);
        if (arp_genre(t, n) == 2 && !memcmp(t + ETH + 14, ip, 4)) { memcpy(mac, t + ETH + 8, 6); return 0; }
    }
    return -1;
}
