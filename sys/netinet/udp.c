/* UDP : les datagrammes entrent dans la file de la prise, avec l'adresse de l'envoyeur */
static void udp_recoit(u32 source, u32 dest, const u8 *seg, u32 n)
{
    if (n < 8) return;
    u32 l = lit16(seg + 4);
    if (l < 8 || l > n) return;
    if (lit16(seg + 6) && somme_transport(source, dest, PROTO_UDP, seg, l)) return;
    u16 pe, pl;                                           /* en ordre reseau */
    memcpy(&pe, seg, 2);
    memcpy(&pl, seg + 2, 2);
    for (int i = 0; i < NSOCK; i++) {
        struct sock *s = &socks[i];
        struct sockaddr_in *x = (void *)s->adr, *pair = (void *)s->adr_pair;
        if (!s->utilise || !s->lie || s->domaine != AF_INET || s->type != SOCK_DGRAM || x->sin_port != pl) continue;
        if (x->sin_addr.s_addr && x->sin_addr.s_addr != conf.adresse) continue;
        if (s->connecte && (pair->sin_addr.s_addr != source || pair->sin_port != pe)) continue;
        struct entete e = { (u16)(l - 8), 0, sizeof(struct sockaddr_in) };
        if (place(s) < sizeof e + e.nadr + e.n) return;   /* file pleine : perdu */
        char adr[ADRMAX];
        pose_inet(adr, source, pe);
        met(s, &e, sizeof e);
        met(s, adr, e.nadr);
        met(s, seg + 8, e.n);
        reveiller(s);
        return;
    }
}
static long udp_envoie(struct sock *s, u32 dest, u16 port, struct msghdr *m, long total)
{
    if (total > MSS + 20 - 8) return -EMSGSIZE;           /* un datagramme tient dans une trame */
    struct sockaddr_in *x = (void *)s->adr;
    long r;
    if (!s->lie && (r = port_libre(s, 0))) return r;
    u8 *u = SEGMENT;
    memcpy(u, &x->sin_port, 2);
    memcpy(u + 2, &port, 2);
    pose16(u + 4, 8 + total);
    pose16(u + 6, 0);
    u32 n = 8;
    for (u64 i = 0; i < m->msg_iovlen; i++) memcpy(u + n, m->msg_iov[i].iov_base, m->msg_iov[i].iov_len), n += m->msg_iov[i].iov_len;
    u16 c = somme_transport(conf.adresse, dest, PROTO_UDP, u, n);
    pose16(u + 6, c ? c : 0xffff);
    if ((r = ip_envoie(dest, PROTO_UDP, n))) return r;
    return total;
}
