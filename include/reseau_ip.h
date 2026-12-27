/* ARP, IPv4 et ICMP "echo" au-dessus de /dev/reseau (lib/libreseau). Les adresses IPv4 sont des
   suites de 4 octets dans l'ordre du reseau. */
#ifndef RESEAU_IP_H
#define RESEAU_IP_H
#include <stddef.h>
#include <stdint.h>
#include <reseau_dev.h>

struct carte { int fd; uint8_t mac[6], ip[4]; };

int ip_lit(const char *texte, uint8_t ip[4]);                     /* "a.b.c.d" ; 0 si correct */
uint16_t somme_internet(const void *, size_t);                    /* somme en complement a un, pret a ecrire */
int carte_ouvre(struct carte *, const uint8_t ip[4]);             /* -1 : pas de carte (errno) */
void carte_ferme(struct carte *);
/* adresse Ethernet d'un voisin ; 0 si trouvee avant le delai, en millisecondes */
int arp_resout(struct carte *, const uint8_t ip[4], uint8_t mac[6], int delai);
/* envoie une demande d'echo par le voisin mac et attend la reponse ; rend le delai en ms, ou -1 */
int icmp_echo(struct carte *, const uint8_t ip[4], const uint8_t mac[6], uint16_t id, uint16_t rang, int delai);
#endif
