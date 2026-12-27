/* en-tetes des trames, communs aux fichiers de la bibliotheque */
#include <libc.h>
#include <reseau_ip.h>

#define ETH 14
static inline void mot_pose(uint8_t *p, unsigned v) { p[0] = v >> 8; p[1] = v; }
static inline unsigned mot_lit(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }

static inline long maintenant_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}
/* la prochaine trame, ou 0 quand le delai (heure limite en ms) est passe */
long trame_attend(struct carte *, uint8_t *trame, long limite);
/* repond a une demande ARP qui nous vise */
void arp_repond(struct carte *, const uint8_t *trame, long n);
