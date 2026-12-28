/* TCP. Un bloc (tcb) par connexion vers l'exterieur ; il survit a la prise le temps de finir la fermeture.
   Reception dans l'ordre seulement ; emission reprise au premier octet non acquitte quand le delai passe. */
#define NTCB 32
#define FIN_ 1
#define SYN_ 2
#define RST_ 4
#define PSH_ 8
#define ACK_ 16
#define ESSAIS 8

enum { LIBRE_T, SYN_ENVOYE, SYN_RECU, OUVERT };
struct tcb {
    int etat;
    struct sock *s, *parent;            /* parent : la prise a l'ecoute, pendant la poignee de main */
    u32 ip;                             /* le correspondant, en ordre reseau */
    u16 port_loc, port_dist;            /* en ordre reseau */
    u32 una, nxt, max, rcv;             /* premier non acquitte, a envoyer, plus loin envoye, attendu */
    u32 fenetre, mss, annoncee;
    u8 *tampon;                         /* len octets a partir de una */
    u32 len;
    u8 fin_voulu, fin_acquitte, fin_recu;
    int essais;
    u64 echeance;                       /* retransmission */
    u64 oubli;                          /* fin de vie du bloc */
};
static struct tcb tcbs[NTCB];

static int avant(u32 a, u32 b) { return (int)(a - b) < 0; }

static void tcp_brut(u32 ip, u16 port_loc, u16 port_dist, u32 seq, u32 ack, int drapeaux, u32 fenetre, const u8 *d, u32 n)
{
    u8 *t = SEGMENT;
    u32 entete = drapeaux & SYN_ ? 24 : 20;
    memset(t, 0, entete);
    memcpy(t, &port_loc, 2);
    memcpy(t + 2, &port_dist, 2);
    pose32(t + 4, seq);
    pose32(t + 8, ack);
    t[12] = entete / 4 << 4;
    t[13] = drapeaux;
    pose16(t + 14, fenetre > 65535 ? 65535 : fenetre);
    if (drapeaux & SYN_) { t[20] = 2; t[21] = 4; pose16(t + 22, MSS); }
    if (n) memcpy(t + entete, d, n);
    pose16(t + 16, somme_transport(conf.adresse, ip, PROTO_TCP, t, entete + n));
    ip_envoie(ip, PROTO_TCP, entete + n);
}
static void envoie(struct tcb *c, u32 seq, int drapeaux, const u8 *d, u32 n)
{
    c->annoncee = c->s ? place(c->s) : SBUF;
    tcp_brut(c->ip, c->port_loc, c->port_dist, seq, c->etat == SYN_ENVOYE ? 0 : c->rcv, drapeaux, c->annoncee, d, n);
}
static void arme(struct tcb *c) { c->echeance = tics + ((u64)HZ / 2 << (c->essais > 5 ? 5 : c->essais)); }

/* libere le bloc ; erreur : ce que la prise, si elle reste, apprendra */
static void abandonne(struct tcb *c, int erreur)
{
    struct sock *s = c->s;
    if (s) {
        s->tcp = NULL;
        if (c->parent) { c->s = NULL; sock_ferme(s); }    /* jamais acceptee : personne ne la tient */
        else {
            if (erreur) s->erreur = erreur;
            if (c->etat != SYN_ENVOYE) s->fin = 1;
            reveiller(s);
        }
    }
    if (c->tampon) page_free(c->tampon);
    memset(c, 0, sizeof *c);
}
static struct tcb *bloc(struct sock *s, u32 ip, u16 port_loc, u16 port_dist)
{
    for (int i = 0; i < NTCB; i++) {
        struct tcb *c = &tcbs[i];
        if (c->etat != LIBRE_T) continue;
        memset(c, 0, sizeof *c);
        if (!(c->tampon = page_alloc())) return NULL;
        c->s = s; c->ip = ip; c->port_loc = port_loc; c->port_dist = port_dist;
        c->mss = 536;
        c->una = (u32)tics * 250007u + i * 65537u;        /* numero initial */
        c->nxt = c->max = c->una;
        s->tcp = c;
        return c;
    }
    return NULL;
}
/* envoie ce que la fenetre du correspondant permet, puis le FIN demande */
static void pousse(struct tcb *c, int sonde)
{
    if (c->etat != OUVERT || c->fin_acquitte) return;
    u32 fenetre = c->fenetre ? c->fenetre : (u32)sonde;       /* fenetre nulle : un octet de sondage */
    u32 debut = c->nxt - c->una;
    while (debut < c->len && debut < fenetre) {
        u32 n = c->len - debut;
        if (n > c->mss) n = c->mss;
        if (n > fenetre - debut) n = fenetre - debut;
        envoie(c, c->nxt, ACK_ | PSH_, c->tampon + debut, n);
        c->nxt += n; debut += n;
    }
    if (c->fin_voulu && debut == c->len) { envoie(c, c->nxt, FIN_ | ACK_, NULL, 0); c->nxt++; }
    if (avant(c->max, c->nxt)) c->max = c->nxt;
    if (!c->echeance && (c->len || c->nxt != c->una)) arme(c);
}
static void tcp_minuteur(void)
{
    for (int i = 0; i < NTCB; i++) {
        struct tcb *c = &tcbs[i];
        if (c->etat == LIBRE_T) continue;
        if (c->oubli && tics >= c->oubli) { abandonne(c, 0); continue; }
        if (!c->echeance || tics < c->echeance) continue;
        /* un correspondant a fenetre nulle mais qui repond n'est pas perdu */
        if (++c->essais > ESSAIS && (c->fenetre || c->etat != OUVERT)) { abandonne(c, ETIMEDOUT); continue; }
        arme(c);
        if (c->etat == SYN_ENVOYE) envoie(c, c->una, SYN_, NULL, 0);
        else if (c->etat == SYN_RECU) envoie(c, c->una, SYN_ | ACK_, NULL, 0);
        else { c->nxt = c->una; pousse(c, 1); }
    }
}
static u32 mss_de(const u8 *seg, u32 entete)
{
    for (u32 i = 20; i + 1 < entete; ) {
        if (seg[i] == 0) break;
        if (seg[i] == 1) { i++; continue; }
        u32 l = seg[i + 1];
        if (l < 2 || i + l > entete) break;
        if (seg[i] == 2 && l == 4) {
            u32 m = lit16(seg + i + 2);
            return m > MSS ? MSS : m < 64 ? 64 : m;
        }
        i += l;
    }
    return 536;
}
/* un SYN pour une prise a l'ecoute */
static int tcp_entrant(u32 source, u16 pe, u16 pl, u32 seq, u32 fenetre, u32 mss)
{
    for (int i = 0; i < NSOCK; i++) {
        struct sock *l = &socks[i];
        struct sockaddr_in *x = (void *)l->adr;
        if (!l->utilise || !l->ecoute || l->domaine != AF_INET || x->sin_port != pl) continue;
        if (x->sin_addr.s_addr && x->sin_addr.s_addr != conf.adresse) continue;
        int attente_ = l->natt;
        for (int k = 0; k < NTCB; k++) attente_ += tcbs[k].etat == SYN_RECU && tcbs[k].parent == l;
        if (attente_ >= l->arriere) return 1;             /* file pleine : le SYN reviendra */
        struct sock *e = sock_alloue(AF_INET, SOCK_STREAM, l->protocole);
        if (!e) return 1;
        e->enfant = 1; e->lie = 1;
        pose_inet(e->adr, conf.adresse, pl); e->adr_n = sizeof *x;
        pose_inet(e->adr_pair, source, pe); e->pair_n = sizeof *x;
        struct tcb *c = bloc(e, source, pl, pe);
        if (!c) { sock_ferme(e); return 1; }
        c->etat = SYN_RECU; c->parent = l; c->rcv = seq + 1; c->fenetre = fenetre; c->mss = mss;
        envoie(c, c->una, SYN_ | ACK_, NULL, 0);
        c->nxt = c->max = c->una + 1;
        arme(c);
        return 1;
    }
    return 0;
}
static void tcp_recoit(u32 source, const u8 *seg, u32 n)
{
    if (n < 20) return;
    u32 entete = (seg[12] >> 4) * 4;
    if (entete < 20 || entete > n) return;
    u16 pe, pl;
    memcpy(&pe, seg, 2);
    memcpy(&pl, seg + 2, 2);
    u32 seq = lit32(seg + 4), ack = lit32(seg + 8), fenetre = lit16(seg + 14);
    int f = seg[13];
    const u8 *d = seg + entete;
    u32 l = n - entete;
    struct tcb *c = NULL;
    for (int i = 0; i < NTCB && !c; i++)
        if (tcbs[i].etat != LIBRE_T && tcbs[i].ip == source && tcbs[i].port_loc == pl && tcbs[i].port_dist == pe) c = &tcbs[i];
    if (!c) {
        if (f & RST_) return;
        if ((f & (SYN_ | ACK_)) == SYN_ && tcp_entrant(source, pe, pl, seq, fenetre, mss_de(seg, entete))) return;
        if (f & ACK_) tcp_brut(source, pl, pe, ack, 0, RST_, 0, NULL, 0);
        else tcp_brut(source, pl, pe, 0, seq + l + !!(f & SYN_) + !!(f & FIN_), RST_ | ACK_, 0, NULL, 0);
        return;
    }
    if (c->etat == SYN_ENVOYE) {
        if ((f & ACK_) && ack != c->una + 1) return;
        if (f & RST_) { if (f & ACK_) abandonne(c, ECONNREFUSED); return; }
        if ((f & (SYN_ | ACK_)) != (SYN_ | ACK_)) return;
        c->etat = OUVERT; c->rcv = seq + 1; c->una = c->nxt = c->max = ack;
        c->fenetre = fenetre; c->mss = mss_de(seg, entete); c->essais = 0; c->echeance = 0;
        c->s->connecte = 1;
        envoie(c, c->nxt, ACK_, NULL, 0);
        reveiller(c->s);
        return;
    }
    if (f & RST_) { if (seq == c->rcv) abandonne(c, ECONNRESET); return; }
    if (f & SYN_) { if (c->etat == SYN_RECU) envoie(c, c->una, SYN_ | ACK_, NULL, 0); else envoie(c, c->nxt, ACK_, NULL, 0); return; }
    if (!(f & ACK_)) return;
    if (c->etat == SYN_RECU) {
        if (ack != c->una + 1) { tcp_brut(source, pl, pe, ack, 0, RST_, 0, NULL, 0); return; }
        struct sock *p = c->parent;
        c->etat = OUVERT; c->una = ack; c->essais = 0; c->echeance = 0; c->parent = NULL;
        c->s->connecte = 1;
        if (p->natt >= NATT) { c->parent = p; abandonne(c, 0); return; }
        p->att[p->natt++] = c->s;
        reveiller(p);
    }
    /* acquittement */
    if (avant(c->una, ack) && !avant(c->max, ack)) {
        u32 pris = ack - c->una;
        if (pris > c->len) { pris = c->len; c->fin_acquitte = c->fin_voulu; }    /* le reste est le FIN */
        memmove(c->tampon, c->tampon + pris, c->len - pris);
        c->len -= pris;
        c->una = ack;
        if (avant(c->nxt, ack)) c->nxt = ack;
        c->essais = 0; c->echeance = 0;
        if (c->nxt != c->una) arme(c);
        if (c->s) reveiller(c->s);
    }
    c->fenetre = fenetre;
    if (c->fenetre) c->essais = 0;
    /* donnees, dans l'ordre */
    int repond = l || (f & FIN_);
    if (avant(seq, c->rcv) && l) {                        /* debut deja recu */
        u32 deja = c->rcv - seq;
        if (deja > l) deja = l;
        d += deja; l -= deja; seq += deja;
    }
    if (l && seq == c->rcv) {
        if (!c->s) { tcp_brut(source, pl, pe, c->nxt, 0, RST_, 0, NULL, 0); abandonne(c, 0); return; }    /* plus personne pour lire */
        u32 k = place(c->s);
        if (k > l) k = l;
        met(c->s, d, k);
        c->rcv += k; seq += k; l -= k;
        if (k) reveiller(c->s);
    }
    if ((f & FIN_) && !l && seq == c->rcv && !c->fin_recu) {
        c->rcv++;
        c->fin_recu = 1;
        if (c->s) { c->s->fin = 1; reveiller(c->s); }
    }
    pousse(c, 0);
    if (repond) envoie(c, c->nxt, ACK_, NULL, 0);
    if (c->fin_acquitte) {
        if (c->fin_recu) c->oubli = c->oubli && c->oubli < tics + 2 * HZ ? c->oubli : tics + 2 * HZ;
        else if (!c->s && !c->oubli) c->oubli = tics + 30 * HZ;
    }
}

/* ---------- du cote des prises ---------- */
static long tcp_connecte(struct file *f, struct sock *s, const char *adr, u64 n)
{
    const struct sockaddr_in *x = (const void *)adr;
    u64 fin = s->delai_e ? tics + s->delai_e : 0;
    long r;
    if (!s->tcp) {
        if (s->erreur) { r = -s->erreur; s->erreur = 0; return r; }
        if (!s->lie && (r = port_libre(s, 0))) return r;
        struct sockaddr_in *moi_a = (void *)s->adr;
        struct tcb *c = bloc(s, x->sin_addr.s_addr, moi_a->sin_port, x->sin_port);
        if (!c) return -ENOBUFS;
        moi_a->sin_addr.s_addr = conf.adresse;
        memcpy(s->adr_pair, adr, ADRMAX); s->pair_n = n;
        c->etat = SYN_ENVOYE;
        envoie(c, c->una, SYN_, NULL, 0);
        c->nxt = c->max = c->una + 1;
        arme(c);
        if (f->flags & O_NONBLOCK) return -EINPROGRESS;
    } else if (f->flags & O_NONBLOCK) return -EALREADY;
    while (!s->connecte) {
        if (s->erreur) { r = -s->erreur; s->erreur = 0; return r; }
        if (!s->tcp) return -ECONNREFUSED;
        if ((r = attend(s, fin))) return r == -EAGAIN ? -ETIMEDOUT : r;
    }
    return 0;
}
static long tcp_emet(struct file *f, struct sock *s, struct msghdr *m, long total, int drapeaux)
{
    int bloque = !(f->flags & O_NONBLOCK) && !(drapeaux & MSG_DONTWAIT);
    u64 fin = s->delai_e ? tics + s->delai_e : 0, v = 0, dans = 0;
    long envoye = 0, r;
    while (envoye < total) {
        struct tcb *c = s->tcp;
        if (!c || s->ferme_e) return envoye ? envoye : casse(drapeaux);
        u32 libre = PAGE - c->len;
        if (!libre) {
            if (!bloque) return envoye ? envoye : -EAGAIN;
            if ((r = attend(s, fin))) return envoye ? envoye : r;
            continue;
        }
        while (libre && v < m->msg_iovlen) {
            u64 k = m->msg_iov[v].iov_len - dans;
            if (k > libre) k = libre;
            memcpy(c->tampon + c->len, (char *)m->msg_iov[v].iov_base + dans, k);
            c->len += k; libre -= k; dans += k; envoye += k;
            if (dans == m->msg_iov[v].iov_len) v++, dans = 0;
        }
        pousse(c, 0);
    }
    return envoye;
}
/* la file de reception s'est videe : le dire si le correspondant croit qu'elle est presque pleine */
static void tcp_fenetre(struct sock *s)
{
    struct tcb *c = s->tcp;
    if (c->etat == OUVERT && c->annoncee < c->mss && place(s) >= c->mss) envoie(c, c->nxt, ACK_, NULL, 0);
}
static int tcp_ecrivable(struct sock *s) { return ((struct tcb *)s->tcp)->len < PAGE; }
static void tcp_ferme_emission(struct sock *s)
{
    struct tcb *c = s->tcp;
    c->fin_voulu = 1;
    pousse(c, 0);
}
static void tcp_ferme(struct sock *s)
{
    for (int i = 0; i < NTCB; i++)                        /* connexions en cours d'une prise a l'ecoute */
        if (tcbs[i].etat == SYN_RECU && tcbs[i].parent == s) {
            tcp_brut(tcbs[i].ip, tcbs[i].port_loc, tcbs[i].port_dist, tcbs[i].nxt, tcbs[i].rcv, RST_ | ACK_, 0, NULL, 0);
            abandonne(&tcbs[i], 0);
        }
    struct tcb *c = s->tcp;
    if (!c) return;
    s->tcp = NULL;
    c->s = NULL;
    if (c->etat != OUVERT) { abandonne(c, 0); return; }
    if (s->lu != s->ecrit) {                              /* des donnees jamais lues : couper net */
        tcp_brut(c->ip, c->port_loc, c->port_dist, c->nxt, c->rcv, RST_ | ACK_, 0, NULL, 0);
        abandonne(c, 0);
        return;
    }
    c->fin_voulu = 1;
    if (c->fin_acquitte && !c->oubli) c->oubli = tics + 30 * HZ;
    pousse(c, 0);
}
