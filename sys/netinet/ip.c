/* Ethernet, ARP, IPv4 et la reponse aux demandes d'echo ICMP */
#define NARP 16
static struct { u32 ip; u8 mac[6]; } arp[NARP];
static int arp_suivant;
/* le dernier paquet qui attend une adresse Ethernet */
static u8 attente[TRAME_MAX];
static u32 attente_n, attente_voisin;
static const u8 diffusion[6] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

static void ether_pose(u8 *t, const u8 *dest, u16 type)
{
    memcpy(t, dest, 6);
    memcpy(t + 6, mac_carte, 6);
    pose16(t + 12, type);
}
static void arp_envoie(int op, const u8 *mac_dest, u32 ip_dest)
{
    u8 t[60];
    memset(t, 0, sizeof t);
    ether_pose(t, mac_dest ? mac_dest : diffusion, TYPE_ARP);
    u8 *a = t + 14;
    pose16(a, 1); pose16(a + 2, TYPE_IP); a[4] = 6; a[5] = 4; pose16(a + 6, op);
    memcpy(a + 8, mac_carte, 6); memcpy(a + 14, &conf.adresse, 4);
    if (mac_dest) memcpy(a + 18, mac_dest, 6);
    memcpy(a + 24, &ip_dest, 4);
    reseau_envoie(t, sizeof t);
}
static const u8 *arp_cherche(u32 ip)
{
    for (int i = 0; i < NARP; i++) if (arp[i].ip == ip) return arp[i].mac;
    return NULL;
}
static void arp_recoit(const u8 *a, u32 n)
{
    u32 source, cible;
    if (n < 28 || lit16(a) != 1 || lit16(a + 2) != TYPE_IP || a[4] != 6 || a[5] != 4) return;
    memcpy(&source, a + 14, 4);
    memcpy(&cible, a + 24, 4);
    if (cible != conf.adresse || !source) return;         /* ne retient que ce qui nous concerne */
    int i = 0;
    while (i < NARP && arp[i].ip != source) i++;
    if (i == NARP) i = arp_suivant = (arp_suivant + 1) % NARP;
    arp[i].ip = source;
    memcpy(arp[i].mac, a + 8, 6);
    if (lit16(a + 6) == 1) arp_envoie(2, a + 8, source);
    if (attente_n && attente_voisin == source) {
        memcpy(attente, a + 8, 6);
        reseau_envoie(attente, attente_n);
        attente_n = 0;
    }
}

static int ip_envoie(u32 dest, int proto, u32 n)
{
    static u16 numero;
    if (!conf.adresse || n > MSS + 20) return -ENETUNREACH;
    u8 *ip = trame + 14;
    memset(ip, 0, 20);
    ip[0] = 0x45; pose16(ip + 2, 20 + n); pose16(ip + 4, ++numero); pose16(ip + 6, 0x4000);
    ip[8] = 64; ip[9] = proto;
    memcpy(ip + 12, &conf.adresse, 4);
    memcpy(ip + 16, &dest, 4);
    pose16(ip + 10, somme_fin(somme_ajoute(0, ip, 20)));
    u32 voisin = route_voisin(dest);
    int tous = dest == 0xffffffffu || dest == (conf.adresse | ~conf.masque);
    if (!tous && !voisin) return -ENETUNREACH;
    const u8 *mac = tous ? diffusion : arp_cherche(voisin);
    u32 longueur = 34 + n < 60 ? 60 : 34 + n;
    if (34 + n < 60) memset(trame + 34 + n, 0, 26 - n);
    ether_pose(trame, mac ? mac : diffusion, TYPE_IP);
    if (mac) reseau_envoie(trame, longueur);
    else {                                                /* le paquet attend la reponse ARP */
        memcpy(attente, trame, longueur);
        attente_n = longueur; attente_voisin = voisin;
        arp_envoie(1, NULL, voisin);
    }
    return 0;
}
static void icmp_recoit(u32 source, const u8 *p, u32 n)
{
    if (n < 8 || n > MSS + 20 || p[0] != 8 || p[1] || somme_fin(somme_ajoute(0, p, n))) return;
    memcpy(SEGMENT, p, n);
    SEGMENT[0] = 0; SEGMENT[2] = SEGMENT[3] = 0;
    pose16(SEGMENT + 2, somme_fin(somme_ajoute(0, SEGMENT, n)));
    ip_envoie(source, PROTO_ICMP, n);
}
/* une trame recue de la carte */
void net_recoit(const u8 *t, u32 n)
{
    if (!conf.adresse || n < 34) return;
    if (lit16(t + 12) == TYPE_ARP) { arp_recoit(t + 14, n - 14); return; }
    if (lit16(t + 12) != TYPE_IP) return;
    const u8 *ip = t + 14;
    u32 entete = (ip[0] & 15) * 4, total = lit16(ip + 2), source, dest;
    if (ip[0] >> 4 != 4 || entete < 20 || total < entete || total > n - 14) return;
    if (lit16(ip + 6) & 0x3fff || somme_fin(somme_ajoute(0, ip, entete))) return;    /* fragments refuses */
    memcpy(&source, ip + 12, 4);
    memcpy(&dest, ip + 16, 4);
    int tous = dest == 0xffffffffu || dest == (conf.adresse | ~conf.masque);
    if (dest != conf.adresse && !(tous && ip[9] == PROTO_UDP)) return;
    const u8 *p = ip + entete;
    u32 m = total - entete;
    if (ip[9] == PROTO_ICMP) icmp_recoit(source, p, m);
    else if (ip[9] == PROTO_UDP) udp_recoit(source, dest, p, m);
    else if (ip[9] == PROTO_TCP && !somme_transport(source, dest, PROTO_TCP, p, m)) tcp_recoit(source, p, m);
}
void net_minuteur(void)
{
    if (!conf.adresse) return;
    reseau_releve();
    tcp_minuteur();
}
long net_ioctl(int req, u64 arg)
{
    if (req == RESEAU_LIT_IP) return copyout(arg, &conf, sizeof conf) ? -EFAULT : 0;
    if (req == RESEAU_LIT_ROUTE || req == RESEAU_AJOUTE_ROUTE || req == RESEAU_RETIRE_ROUTE) {
        struct reseau_route r;
        if (req != RESEAU_LIT_ROUTE && cur->euid) return -EPERM;
        if (copyin(&r, arg, sizeof r)) return -EFAULT;
        if (req != RESEAU_LIT_ROUTE) return route_change(req == RESEAU_AJOUTE_ROUTE, &r, &conf);
        if (route_lit(r.rang, &r)) return -ESRCH;
        return copyout(arg, &r, sizeof r) ? -EFAULT : 0;
    }
    if (cur->euid) return -EPERM;
    struct reseau_ip c;
    if (copyin(&c, arg, sizeof c)) return -EFAULT;
    conf = c;
    route_refait(&conf);
    memset(arp, 0, sizeof arp);
    attente_n = 0;
    reseau_mac(mac_carte);
    return 0;
}
