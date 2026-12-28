/* Pile Ethernet, ARP, IPv4, ICMP, UDP et TCP. Incluse dans sys/net/sock.c, dont elle partage les prises.
   Une seule carte ; pas de fragments, pas d'options IP, pas de controle de congestion.
   La carte n'a pas d'interruption : net_minuteur la releve a chaque tic. */
#ifndef NETINET_H
#define NETINET_H
#include "../dev/pilote.h"
#include "reseau_dev.h"

#define TYPE_IP 0x0800
#define TYPE_ARP 0x0806
#define PROTO_ICMP 1
#define PROTO_TCP 6
#define PROTO_UDP 17
#define MSS 1460

struct sock;
static struct reseau_ip conf;                             /* adresse 0 : eteinte */
static u8 mac_carte[6];

static u32 lit32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void pose32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static u16 lit16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static void pose16(u8 *p, u16 v) { p[0] = v >> 8; p[1] = v; }

static u32 somme_ajoute(u32 s, const void *v, u32 n)
{
    const u8 *p = v;
    for (; n > 1; n -= 2, p += 2) s += lit16(p);
    if (n) s += p[0] << 8;
    return s;
}
static u16 somme_fin(u32 s)
{
    while (s >> 16) s = (s & 0xffff) + (s >> 16);
    return (u16)~s;
}
/* somme de TCP et UDP : un pseudo en-tete avec les adresses precede le segment */
static u16 somme_transport(u32 source, u32 dest, int proto, const u8 *seg, u32 n)
{
    u32 s = somme_ajoute(0, &source, 4);
    s = somme_ajoute(s, &dest, 4);
    return somme_fin(somme_ajoute(s + proto + n, seg, n));
}

/* la place des donnees dans la trame en preparation : apres Ethernet (14) et IPv4 (20) */
static u8 trame[TRAME_MAX];
#define SEGMENT (trame + 34)
static int ip_envoie(u32 dest, int proto, u32 n);         /* envoie les n octets poses dans SEGMENT */

static void udp_recoit(u32 source, u32 dest, const u8 *seg, u32 n);
static void tcp_recoit(u32 source, const u8 *seg, u32 n);
static void tcp_minuteur(void);
static long udp_envoie(struct sock *s, u32 dest, u16 port, struct msghdr *m, long total);
static long tcp_connecte(struct file *f, struct sock *s, const char *adr, u64 n);
static long tcp_emet(struct file *f, struct sock *s, struct msghdr *m, long total, int drapeaux);
static void tcp_fenetre(struct sock *s);
static void tcp_ferme(struct sock *s);
static void tcp_ferme_emission(struct sock *s);
static int tcp_ecrivable(struct sock *s);

/* une adresse de cette machine ? (en ordre reseau) */
static int a_moi(u32 a) { return a == 0 || (a & 0xff) == 127 || (conf.adresse && a == conf.adresse); }
#endif
