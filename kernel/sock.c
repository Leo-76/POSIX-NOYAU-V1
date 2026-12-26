/* Prises : AF_UNIX et boucle locale AF_INET (127.0.0.0/8). Il n'y a pas de pile de protocoles :
 * les octets passent d'une file de reception a l'autre dans le noyau. */
#include "k.h"

#define NSOCK 64
#define NPAGE 4
#define SBUF (NPAGE * PAGE)
#define NATT SOMAXCONN
#define NDROITS 4
#define NFDS 8
#define ADRMAX sizeof(struct sockaddr_un)

struct droits { u32 pos; int n; struct file *f[NFDS]; };
struct sock {
    u8 utilise, lie, ecoute, connecte, ferme_l, ferme_e, fin, enfant;
    int domaine, type, protocole, erreur;
    u8 *page[NPAGE];
    u32 lu, ecrit;                       /* file de reception ; en messages, chacun a son en-tete */
    struct sock *pair;
    char adr[ADRMAX], adr_pair[ADRMAX];
    int adr_n, pair_n;
    struct inode *noeud;                 /* AF_UNIX : le fichier cree par bind */
    struct sock *att[NATT]; int natt, arriere;
    struct droits droits[NDROITS]; int ndroits;
    u64 delai_l, delai_e;                /* SO_RCVTIMEO et SO_SNDTIMEO, en tics */
    u32 options;                         /* drapeaux de SO_*, un bit par numero */
    int nodelay;
    struct linger linger;
};
struct entete { u16 n; u8 ndroits, nadr; };
static struct sock socks[NSOCK];

static int messages(struct sock *s) { return s->type != SOCK_STREAM; }
static int a_connexion(struct sock *s) { return s->type != SOCK_DGRAM; }
static u16 echange(u16 v) { return (u16)(v << 8 | v >> 8); }
static u32 octet_de(struct sock *s, u32 i) { return i % SBUF; }
static void met(struct sock *s, const void *src, u32 n)
{
    const u8 *c = src;
    for (u32 i = 0; i < n; i++, s->ecrit++) s->page[octet_de(s, s->ecrit) / PAGE][s->ecrit % PAGE] = c[i];
}
static void prend(struct sock *s, u32 pos, void *dst, u32 n)
{
    u8 *c = dst;
    for (u32 i = 0; i < n; i++, pos++) c[i] = s->page[octet_de(s, pos) / PAGE][pos % PAGE];
}
static u32 place(struct sock *s) { return SBUF - (s->ecrit - s->lu); }

static struct sock *sock_alloue(int domaine, int type, int protocole)
{
    for (int i = 0; i < NSOCK; i++) if (!socks[i].utilise) {
        struct sock *s = &socks[i];
        memset(s, 0, sizeof *s);
        for (int k = 0; k < NPAGE; k++) if (!(s->page[k] = page_alloc())) { while (k) page_free(s->page[--k]); return NULL; }
        s->utilise = 1; s->domaine = domaine; s->type = type; s->protocole = protocole;
        return s;
    }
    return NULL;
}
static void lache_droits(struct droits *d) { for (int i = 0; i < d->n; i++) file_lache(d->f[i]); d->n = 0; }
static void retire_droits(struct sock *s) { memmove(s->droits, s->droits + 1, --s->ndroits * sizeof *s->droits); }

void sock_ferme(struct sock *s)
{
    while (s->natt) sock_ferme(s->att[--s->natt]);
    for (int i = 0; i < NSOCK; i++) {
        struct sock *p = &socks[i];
        if (!p->utilise || p->pair != s) continue;
        p->pair = NULL;
        if (a_connexion(p)) { p->fin = 1; if (s->lu != s->ecrit || (s->enfant && !s->connecte)) p->erreur = ECONNRESET; }
        reveiller(p);
    }
    s->utilise = 0;
    reveiller(s);
    if (s->noeud) iput(s->noeud);
    s->noeud = NULL;
    while (s->ndroits) { struct droits d = s->droits[0]; retire_droits(s); lache_droits(&d); }
    for (int k = 0; k < NPAGE; k++) page_free(s->page[k]);
}

/* ---------- descripteurs ---------- */
/* donne un descripteur a la prise ; en cas d'echec elle reste a l'appelant */
static long installe(struct sock *s, int drapeaux)
{
    int fd = fd_libre(0);
    if (fd < 0) return fd;
    struct file *f = file_alloue();
    if (!f) return -ENFILE;
    struct inode *ip = ialloc(S_IFSOCK | 0777, 0);     /* sans nom : fstat et S_ISSOCK */
    if (!ip) { f->refs = 0; return -ENFILE; }
    f->ip = iget(ip); f->sock = s; f->flags = O_RDWR | (drapeaux & SOCK_NONBLOCK ? O_NONBLOCK : 0);
    cur->fd[fd] = f;
    if (drapeaux & SOCK_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd);
    return fd;
}
static long sock_cree(int domaine, int type, int protocole, struct sock **s)
{
    int t = type & ~(SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (domaine != AF_UNIX && domaine != AF_INET) return -EAFNOSUPPORT;
    if (t != SOCK_STREAM && t != SOCK_DGRAM && !(t == SOCK_SEQPACKET && domaine == AF_UNIX)) return -EPROTOTYPE;
    if (protocole && !(domaine == AF_INET && protocole == (t == SOCK_STREAM ? IPPROTO_TCP : IPPROTO_UDP))) return -EPROTONOSUPPORT;
    if (!(*s = sock_alloue(domaine, t, protocole))) return -ENOBUFS;
    return 0;
}

/* ---------- adresses ---------- */
static long adresse_lit(struct sock *s, u64 u, u64 n, char *adr)
{
    memset(adr, 0, ADRMAX);
    if (n < 2 || n > ADRMAX) return -EINVAL;
    if (copyin(adr, u, n)) return -EFAULT;
    if (((struct sockaddr *)adr)->sa_family != s->domaine) return -EAFNOSUPPORT;
    if (s->domaine == AF_INET && n < sizeof(struct sockaddr_in)) return -EINVAL;
    return 0;
}
static long adresse_rend(const char *adr, int n, u64 u, u64 ulen)
{
    socklen_t cap;
    if (!u) return 0;
    if (copyin(&cap, ulen, sizeof cap)) return -EFAULT;
    if (cap && n && copyout(u, adr, cap < (u32)n ? cap : (u32)n)) return -EFAULT;
    cap = n;
    return copyout(ulen, &cap, sizeof cap) ? -EFAULT : 0;
}
static int adresse_unix(const char *adr, char *chemin)
{
    const struct sockaddr_un *a = (const void *)adr;
    int i = 0;
    for (; i < (int)sizeof a->sun_path && a->sun_path[i]; i++) chemin[i] = a->sun_path[i];
    chemin[i] = 0;
    return i;
}
static int locale(u32 a) { return a == 0 || (a & 0xff) == 127; }           /* en ordre reseau */
static struct sock *port_pris(struct sock *moi_s, int type, u16 port, u32 a)
{
    for (int i = 0; i < NSOCK; i++) {
        struct sock *p = &socks[i];
        struct sockaddr_in *x = (void *)p->adr;
        if (p->utilise && p != moi_s && p->lie && !p->enfant && p->domaine == AF_INET && p->type == type && x->sin_port == port
            && (!a || !x->sin_addr.s_addr || x->sin_addr.s_addr == a)) return p;
    }
    return NULL;
}
static void pose_inet(char *adr, u32 a, u16 port)
{
    struct sockaddr_in *x = (void *)adr;
    memset(x, 0, sizeof *x);
    x->sin_family = AF_INET; x->sin_addr.s_addr = a; x->sin_port = port;
}
static long port_libre(struct sock *s, u32 a)
{
    static u16 suivant = 49152;
    for (int i = 0; i < 16384; i++) {
        u16 p = suivant;
        suivant = suivant == 65535 ? 49152 : suivant + 1;
        if (!port_pris(s, s->type, echange(p), a)) { pose_inet(s->adr, a, echange(p)); s->adr_n = sizeof(struct sockaddr_in); s->lie = 1; return 0; }
    }
    return -EADDRINUSE;
}
static long sock_lie(struct sock *s, const char *adr, u64 n)
{
    if (s->lie) return -EINVAL;
    if (s->domaine == AF_UNIX) {
        char chemin[109]; struct inode *ip; long r;
        if (!adresse_unix(adr, chemin)) return -EINVAL;
        if ((r = fs_cree(chemin, S_IFSOCK | (0777 & ~cur->umask), 0, &ip))) return r == -EEXIST ? -EADDRINUSE : r;
        s->noeud = iget(ip);
        memcpy(s->adr, adr, ADRMAX); s->adr_n = n; s->lie = 1;
        return 0;
    }
    const struct sockaddr_in *x = (const void *)adr;
    u32 a = x->sin_addr.s_addr;
    if (!locale(a)) return -EADDRNOTAVAIL;
    if (!x->sin_port) return port_libre(s, a);
    if (echange(x->sin_port) < 1024 && cur->euid) return -EACCES;
    if (port_pris(s, s->type, x->sin_port, a)) return -EADDRINUSE;
    pose_inet(s->adr, a, x->sin_port); s->adr_n = sizeof *x; s->lie = 1;
    return 0;
}
/* la prise designee par une adresse */
static long destinataire(struct sock *s, const char *adr, struct sock **d)
{
    *d = NULL;
    if (s->domaine == AF_UNIX) {
        char chemin[109]; struct inode *ip; long r;
        if (!adresse_unix(adr, chemin)) return -EINVAL;
        if ((r = namei(chemin, &ip))) return r;
        if ((r = permission(ip, W_OK))) return r;
        for (int i = 0; i < NSOCK; i++) if (socks[i].utilise && socks[i].noeud == ip) {
            if (socks[i].type != s->type) return -EPROTOTYPE;
            *d = &socks[i];
            return 0;
        }
        return -ECONNREFUSED;
    }
    const struct sockaddr_in *x = (const void *)adr;
    if (!locale(x->sin_addr.s_addr)) return -ENETUNREACH;
    *d = port_pris(NULL, s->type, x->sin_port, x->sin_addr.s_addr ? x->sin_addr.s_addr : 0x0100007f);
    return *d ? 0 : -ECONNREFUSED;
}

/* dort sur la prise c ; fin = 0 : sans echeance */
static long attend(void *c, u64 fin)
{
    if (fin && tics >= fin) return -EAGAIN;
    moi->reveil = fin;
    int coupe = dormir(c);
    moi->reveil = 0;
    return coupe ? (fin ? -EINTR : -ERESTART) : 0;
}

static long connecte(struct file *f, struct sock *s, const char *adr, u64 n)
{
    struct sock *d;
    long r;
    if (s->type == SOCK_DGRAM) {
        if ((r = destinataire(s, adr, &d)) && !(s->domaine == AF_INET && r == -ECONNREFUSED)) return r;
        if (s->domaine == AF_INET && !s->lie && (r = port_libre(s, 0x0100007f))) return r;
        memcpy(s->adr_pair, adr, ADRMAX); s->pair_n = n; s->pair = d; s->connecte = 1;
        return 0;
    }
    if (s->connecte) return -EISCONN;
    if (s->ecoute) return -EOPNOTSUPP;
    u64 fin = s->delai_e ? tics + s->delai_e : 0;
    for (;;) {
        if ((r = destinataire(s, adr, &d))) return r;
        if (!d->ecoute) return -ECONNREFUSED;
        if (d->natt < d->arriere) break;
        if (s->domaine != AF_UNIX) return -ECONNREFUSED;
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if ((r = attend(d, fin))) return r;
    }
    if (s->domaine == AF_INET && !s->lie && (r = port_libre(s, 0x0100007f))) return r;
    struct sock *e = sock_alloue(s->domaine, s->type, s->protocole);       /* le cote serveur */
    if (!e) return -ENOBUFS;
    e->enfant = e->connecte = 1;
    memcpy(e->adr, d->adr, ADRMAX); e->adr_n = d->adr_n;
    if (s->domaine == AF_INET) { ((struct sockaddr_in *)e->adr)->sin_addr.s_addr = 0x0100007f; e->lie = 1; }
    memcpy(e->adr_pair, s->adr, ADRMAX); e->pair_n = s->adr_n;
    memcpy(s->adr_pair, adr, ADRMAX); s->pair_n = n;
    e->pair = s; s->pair = e; s->connecte = 1;
    d->att[d->natt++] = e;
    reveiller(d);
    return 0;
}
static long accepte(struct file *f, struct sock *s, u64 uadr, u64 ulen, int drapeaux)
{
    if (drapeaux & ~(SOCK_NONBLOCK | SOCK_CLOEXEC)) return -EINVAL;
    if (!a_connexion(s)) return -EOPNOTSUPP;
    if (!s->ecoute) return -EINVAL;
    u64 fin = s->delai_l ? tics + s->delai_l : 0;
    long r;
    while (!s->natt) {
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if ((r = attend(s, fin))) return r;
    }
    struct sock *e = s->att[0];
    char pair[ADRMAX];
    int np = e->pair_n;
    memcpy(pair, e->adr_pair, ADRMAX);
    if (!np) { sa_family_t fam = e->domaine; memcpy(pair, &fam, sizeof fam); np = sizeof fam; }     /* client sans nom */
    if ((r = adresse_rend(pair, np, uadr, ulen))) return r;
    if ((r = installe(e, drapeaux)) < 0) return r;
    memmove(s->att, s->att + 1, --s->natt * sizeof *s->att);
    reveiller(s);
    return r;
}

/* ---------- emission ---------- */
static long total_iov(struct msghdr *m, int ecriture)
{
    u64 t = 0;
    for (u64 i = 0; i < m->msg_iovlen; i++) {
        if (m->msg_iov[i].iov_len > 0x7fffffff) return -EINVAL;
        if (!user_ok((u64)m->msg_iov[i].iov_base, m->msg_iov[i].iov_len, ecriture)) return -EFAULT;
        t += m->msg_iov[i].iov_len;
    }
    return t > 0x7fffffff ? -EINVAL : (long)t;
}
/* les descripteurs passes avec un message (SCM_RIGHTS) */
static long droits_lit(struct sock *s, struct msghdr *m, struct droits *d)
{
    d->n = 0;
    if (!m->msg_control || m->msg_controllen < sizeof(struct cmsghdr)) return 0;
    struct cmsghdr c;
    if (copyin(&c, (u64)m->msg_control, sizeof c)) return -EFAULT;
    if (s->domaine != AF_UNIX || c.cmsg_level != SOL_SOCKET || c.cmsg_type != SCM_RIGHTS || c.cmsg_len < sizeof c || c.cmsg_len > m->msg_controllen) return -EINVAL;
    int n = (c.cmsg_len - sizeof c) / sizeof(int), fds[NFDS];
    if (n > NFDS) return -EINVAL;
    if (copyin(fds, (u64)m->msg_control + sizeof c, n * sizeof(int))) return -EFAULT;
    for (int i = 0; i < n; i++) if (!fd_get(fds[i])) return -EBADF;
    for (int i = 0; i < n; i++) { d->f[i] = fd_get(fds[i]); d->f[i]->refs++; }
    d->n = n;
    return 0;
}
static long casse(int drapeaux) { if (!(drapeaux & MSG_NOSIGNAL)) signal_envoie(cur, SIGPIPE); return -EPIPE; }

static long emet(struct file *f, struct sock *s, struct msghdr *m, const char *adr, int nadr, int drapeaux)
{
    if (drapeaux & MSG_OOB) return -EOPNOTSUPP;
    long total = total_iov(m, 0), r;
    if (total < 0) return total;
    if (s->erreur) { r = -s->erreur; s->erreur = 0; return r; }
    int bloque = !(f->flags & O_NONBLOCK) && !(drapeaux & MSG_DONTWAIT);
    u64 fin = s->delai_e ? tics + s->delai_e : 0;
    if (a_connexion(s)) {
        if (s->ferme_e) return casse(drapeaux);
        if (!s->connecte) return -ENOTCONN;
    } else if (!adr && !s->connecte) return -EDESTADDRREQ;
    if (messages(s) && total > (long)(SBUF - sizeof(struct entete) - ADRMAX)) return -EMSGSIZE;
    struct droits d;
    if ((r = droits_lit(s, m, &d))) return r;
    long envoye = 0;
    u64 v = 0, dans = 0;                  /* position dans les tampons */
    for (;;) {
        struct sock *dst = s->pair;
        if (!a_connexion(s)) {
            /* connectee : le correspondant est deja connu (socketpair n'a pas d'adresse) */
            if (!adr && s->pair) r = 0;
            else r = destinataire(s, adr ? adr : s->adr_pair, &dst);
            if (r == -ECONNREFUSED && s->domaine == AF_INET) {             /* datagramme perdu */
                if (!s->lie) port_libre(s, 0x0100007f);
                r = total; goto fin_;
            }
            if (r) goto fin_;
            if (dst->connecte && dst->pair != s && dst->type == SOCK_DGRAM) {
                if (s->domaine == AF_UNIX) { r = -EPERM; goto fin_; }
                r = total; goto fin_;
            }
            if (s->domaine == AF_INET && !s->lie && (r = port_libre(s, 0x0100007f))) goto fin_;
        } else if (!dst || dst->ferme_l) { r = envoye ? envoye : casse(drapeaux); goto fin_; }

        u32 besoin;
        if (messages(s)) besoin = sizeof(struct entete) + (a_connexion(s) ? 0 : s->adr_n) + total;
        else besoin = 1;
        if (place(dst) >= besoin && (!d.n || dst->ndroits < NDROITS)) {
            if (d.n) { d.pos = dst->ecrit; dst->droits[dst->ndroits++] = d; }
            if (messages(s)) {
                struct entete e = { (u16)total, (u8)(d.n != 0), (u8)(a_connexion(s) ? 0 : s->adr_n) };
                if (s->domaine == AF_INET && !a_connexion(s)) {
                    char moi_a[ADRMAX];
                    pose_inet(moi_a, 0x0100007f, ((struct sockaddr_in *)s->adr)->sin_port);
                    met(dst, &e, sizeof e); met(dst, moi_a, e.nadr);
                } else { met(dst, &e, sizeof e); met(dst, s->adr, e.nadr); }
                for (u64 i = 0; i < m->msg_iovlen; i++) met(dst, m->msg_iov[i].iov_base, m->msg_iov[i].iov_len);
                d.n = 0;
                reveiller(dst);
                return total;
            }
            d.n = 0;
            while (v < m->msg_iovlen && place(dst)) {
                u64 n = m->msg_iov[v].iov_len - dans;
                if (n > place(dst)) n = place(dst);
                met(dst, (char *)m->msg_iov[v].iov_base + dans, n);
                dans += n; envoye += n;
                if (dans == m->msg_iov[v].iov_len) v++, dans = 0;
            }
            reveiller(dst);
            if (envoye >= total) return envoye;
            continue;
        }
        if (!a_connexion(s) && s->domaine == AF_INET) { r = total; goto fin_; }   /* file pleine : perdu */
        if (!bloque) { r = envoye ? envoye : -EAGAIN; goto fin_; }
        if ((r = attend(dst, fin))) { if (envoye) r = envoye; goto fin_; }
    }
fin_:
    lache_droits(&d);
    return r;
}

/* ---------- reception ---------- */
static void droits_rend(struct msghdr *m, struct droits *d, int drapeaux, int *sortie, u64 *lg)
{
    u64 cap = m->msg_control ? m->msg_controllen : 0;
    int n = cap > sizeof(struct cmsghdr) ? (int)((cap - sizeof(struct cmsghdr)) / sizeof(int)) : 0, mis = 0;
    if (n > d->n) n = d->n;
    for (; mis < n; mis++) {
        int fd = fd_libre(0);
        if (fd < 0) break;
        if (copyout((u64)m->msg_control + sizeof(struct cmsghdr) + mis * sizeof(int), &fd, sizeof fd)) break;
        cur->fd[fd] = d->f[mis]; d->f[mis]->refs++;
        if (drapeaux & MSG_CMSG_CLOEXEC) cur->cloexec |= 1u << fd; else cur->cloexec &= ~(1u << fd);
    }
    if (mis < d->n) *sortie |= MSG_CTRUNC;
    if (mis) {
        struct cmsghdr c = { sizeof c + mis * sizeof(int), SOL_SOCKET, SCM_RIGHTS };
        if (!copyout((u64)m->msg_control, &c, sizeof c)) *lg = c.cmsg_len;
    }
    lache_droits(d);
}
/* recopie n octets de la file, a partir de pos, dans les tampons en sautant les "deja" premiers */
static void vers_iov(struct sock *s, struct msghdr *m, u64 deja, u32 pos, u64 n)
{
    for (u64 i = 0; i < m->msg_iovlen && n; i++) {
        u64 l = m->msg_iov[i].iov_len;
        if (deja >= l) { deja -= l; continue; }
        u64 k = l - deja < n ? l - deja : n;
        prend(s, pos, (char *)m->msg_iov[i].iov_base + deja, k);
        pos += k; n -= k; deja = 0;
    }
}
static long recoit(struct file *f, struct sock *s, struct msghdr *m, int drapeaux, char *adr, int *nadr)
{
    if (drapeaux & MSG_OOB) return -EINVAL;               /* pas de donnees hors bande */
    long total = total_iov(m, 1), r;
    if (total < 0) return total;
    if (a_connexion(s) && !s->connecte) return -ENOTCONN;
    int bloque = !(f->flags & O_NONBLOCK) && !(drapeaux & MSG_DONTWAIT), peek = drapeaux & MSG_PEEK;
    u64 fin = s->delai_l ? tics + s->delai_l : 0, pris = 0, lg = 0;
    int sortie = 0;
    *nadr = 0;
    for (;;) {
        if (s->lu != s->ecrit) {
            if (messages(s)) {
                struct entete e;
                prend(s, s->lu, &e, sizeof e);
                u32 debut = s->lu + sizeof e + e.nadr;
                if (e.nadr) { prend(s, s->lu + sizeof e, adr, e.nadr); *nadr = e.nadr; }
                u64 k = e.n < total ? e.n : (u64)total;
                vers_iov(s, m, 0, debut, k);
                if (k < e.n) sortie |= MSG_TRUNC;
                if (s->type == SOCK_SEQPACKET) sortie |= MSG_EOR;
                if (!peek) {
                    if (e.ndroits && s->ndroits) { struct droits d = s->droits[0]; retire_droits(s); droits_rend(m, &d, drapeaux, &sortie, &lg); }
                    s->lu = debut + e.n;
                    reveiller(s);
                }
                r = drapeaux & MSG_TRUNC ? e.n : (long)k;
                break;
            }
            /* un flot : ne pas franchir le debut d'un envoi qui porte des descripteurs */
            u64 n = s->ecrit - s->lu;
            int porte = s->ndroits && s->droits[0].pos == s->lu;
            if (porte && pris) { r = pris; break; }
            if (s->ndroits > porte) { u64 l = s->droits[porte].pos - s->lu; if (l < n) n = l; }
            if (n > total - pris) n = total - pris;
            vers_iov(s, m, pris, s->lu, n);
            pris += n;
            if (!peek) {
                if (porte && n) { struct droits d = s->droits[0]; retire_droits(s); droits_rend(m, &d, drapeaux, &sortie, &lg); }
                s->lu += n;
                reveiller(s);
            }
            if (pris >= (u64)total || porte || peek || !(drapeaux & MSG_WAITALL)) { r = pris; break; }
            continue;
        }
        if (s->erreur) { r = pris ? (long)pris : -s->erreur; if (!pris) s->erreur = 0; break; }
        if (s->fin || s->ferme_l || (!messages(s) && !total)) { r = pris; break; }
        if (!bloque) { r = pris ? (long)pris : -EAGAIN; break; }
        if ((r = attend(s, fin))) { if (pris) r = pris; break; }
    }
    if (r >= 0) { m->msg_flags = sortie; m->msg_controllen = lg; }
    if (r >= 0 && !messages(s)) *nadr = 0;
    return r;
}

long sock_lit(struct file *f, u64 buf, u64 n)
{
    struct iovec v = { (void *)buf, n };
    struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
    char adr[ADRMAX]; int na;
    return recoit(f, f->sock, &m, 0, adr, &na);
}
long sock_ecrit(struct file *f, u64 buf, u64 n)
{
    struct iovec v = { (void *)buf, n };
    struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
    return emet(f, f->sock, &m, NULL, 0, 0);
}
/* pour select et poll : 1 lisible, 2 ecrivable, 4 raccroche, 8 erreur */
int sock_poll(struct sock *s)
{
    int r = 0;
    if (s->ecoute) return s->natt ? 1 : 0;
    if (s->lu != s->ecrit || s->fin || s->ferme_l || s->erreur) r |= 1;
    if (s->erreur) r |= 8 | 2;
    if (a_connexion(s)) {
        if (!s->connecte) r |= 4 | 2;
        else if (s->fin) r |= 4 | 2;
        else if (s->ferme_e || (s->pair && place(s->pair))) r |= 2;
    } else if (!s->pair || place(s->pair) > 512) r |= 2;
    return r;
}

/* ---------- options ---------- */
static long option_pose(struct sock *s, int niveau, int nom, u64 u, u64 n)
{
    int v;
    if (niveau == IPPROTO_TCP && nom == TCP_NODELAY && s->domaine == AF_INET && s->type == SOCK_STREAM) {
        if (n < sizeof v || copyin(&v, u, sizeof v)) return -EINVAL;
        s->nodelay = v != 0;                  /* rien n'est jamais retarde sur la boucle locale */
        return 0;
    }
    if (niveau != SOL_SOCKET) return -ENOPROTOOPT;
    if (nom == SO_RCVTIMEO || nom == SO_SNDTIMEO) {
        struct timeval t;
        if (n < sizeof t) return -EINVAL;
        if (copyin(&t, u, sizeof t)) return -EFAULT;
        if (t.tv_usec < 0 || t.tv_usec >= 1000000) return -EDOM;
        u64 d = t.tv_sec < 0 ? 0 : (u64)t.tv_sec * HZ + (t.tv_usec + 1000000 / HZ - 1) / (1000000 / HZ);
        if (nom == SO_RCVTIMEO) s->delai_l = d; else s->delai_e = d;
        return 0;
    }
    if (nom == SO_LINGER) {
        if (n < sizeof s->linger) return -EINVAL;
        return copyin(&s->linger, u, sizeof s->linger) ? -EFAULT : 0;
    }
    if (nom != SO_DEBUG && nom != SO_REUSEADDR && nom != SO_DONTROUTE && nom != SO_BROADCAST && nom != SO_KEEPALIVE && nom != SO_OOBINLINE) return -ENOPROTOOPT;
    if (n < sizeof v) return -EINVAL;
    if (copyin(&v, u, sizeof v)) return -EFAULT;
    if (v) s->options |= 1u << nom; else s->options &= ~(1u << nom);
    return 0;
}
static long option_lit(struct sock *s, int niveau, int nom, u64 u, u64 ulen)
{
    union { int i; struct timeval t; struct linger l; } v;
    u32 n = sizeof v.i;
    memset(&v, 0, sizeof v);
    if (niveau == IPPROTO_TCP && nom == TCP_NODELAY) v.i = s->nodelay;
    else if (niveau != SOL_SOCKET) return -ENOPROTOOPT;
    else switch (nom) {
    case SO_TYPE: v.i = s->type; break;
    case SO_DOMAIN: v.i = s->domaine; break;
    case SO_PROTOCOL: v.i = s->protocole ? s->protocole : s->domaine != AF_INET ? 0 : s->type == SOCK_STREAM ? IPPROTO_TCP : IPPROTO_UDP; break;
    case SO_ERROR: v.i = s->erreur; s->erreur = 0; break;
    case SO_ACCEPTCONN: v.i = s->ecoute; break;
    case SO_SNDBUF: case SO_RCVBUF: v.i = SBUF; break;
    case SO_RCVLOWAT: case SO_SNDLOWAT: v.i = 1; break;
    case SO_LINGER: v.l = s->linger; n = sizeof v.l; break;
    case SO_RCVTIMEO: case SO_SNDTIMEO: {
        u64 d = nom == SO_RCVTIMEO ? s->delai_l : s->delai_e;
        v.t.tv_sec = d / HZ; v.t.tv_usec = d % HZ * (1000000 / HZ); n = sizeof v.t; break;
    }
    case SO_DEBUG: case SO_REUSEADDR: case SO_DONTROUTE: case SO_BROADCAST: case SO_KEEPALIVE: case SO_OOBINLINE: v.i = s->options >> nom & 1; break;
    default: return -ENOPROTOOPT;
    }
    socklen_t cap;
    if (copyin(&cap, ulen, sizeof cap)) return -EFAULT;
    if (cap > n) cap = n;
    if (copyout(u, &v, cap) || copyout(ulen, &cap, sizeof cap)) return -EFAULT;
    return 0;
}

/* ---------- appels ---------- */
static long sur_prise(struct cadre *c, struct file *f)
{
    struct sock *s = f->sock;
    u64 a2 = c->rsi, a3 = c->rdx, a4 = c->r10, a5 = c->r8, a6 = c->r9;
    char adr[ADRMAX]; long r; int nadr = 0;
    switch (c->rax) {
    case SYS_bind: if ((r = adresse_lit(s, a2, a3, adr))) return r; return sock_lie(s, adr, a3);
    case SYS_listen:
        if (!a_connexion(s)) return -EOPNOTSUPP;
        if (s->connecte) return -EINVAL;
        if (!s->lie) { if (s->domaine == AF_UNIX) return -EDESTADDRREQ; if ((r = port_libre(s, 0))) return r; }
        s->arriere = (int)a2 < 1 ? 1 : (int)a2 > NATT ? NATT : (int)a2;
        s->ecoute = 1;
        return 0;
    case SYS_accept: return accepte(f, s, a2, a3, 0);
    case SYS_accept4: return accepte(f, s, a2, a3, (int)a4);
    case SYS_connect:
        if (s->type == SOCK_DGRAM && a3 >= 2) {
            sa_family_t fam;
            if (copyin(&fam, a2, sizeof fam)) return -EFAULT;
            if (fam == AF_UNSPEC) { s->connecte = 0; s->pair = NULL; s->pair_n = 0; return 0; }
        }
        if ((r = adresse_lit(s, a2, a3, adr))) return r;
        return connecte(f, s, adr, a3);
    case SYS_sendto: {
        struct iovec v = { (void *)a2, a3 };
        struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
        if (a5) {
            if (a_connexion(s)) return s->connecte ? -EISCONN : -EOPNOTSUPP;
            if ((r = adresse_lit(s, a5, a6, adr))) return r;
        }
        return emet(f, s, &m, a5 ? adr : NULL, a6, (int)a4);
    }
    case SYS_recvfrom: {
        struct iovec v = { (void *)a2, a3 };
        struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
        if ((r = recoit(f, s, &m, (int)a4, adr, &nadr)) < 0) return r;
        if (a5) { long e = adresse_rend(adr, nadr, a5, a6); if (e) return e; }
        return r;
    }
    case SYS_sendmsg: case SYS_recvmsg: {
        struct msghdr m; struct iovec v[16];
        if (copyin(&m, a2, sizeof m)) return -EFAULT;
        if (m.msg_iovlen > 16) return -EMSGSIZE;
        if (copyin(v, (u64)m.msg_iov, m.msg_iovlen * sizeof *v)) return -EFAULT;
        m.msg_iov = v;
        if (c->rax == SYS_sendmsg) {
            if (m.msg_name) {
                if (a_connexion(s)) return s->connecte ? -EISCONN : -EOPNOTSUPP;
                if ((r = adresse_lit(s, (u64)m.msg_name, m.msg_namelen, adr))) return r;
            }
            return emet(f, s, &m, m.msg_name ? adr : NULL, m.msg_namelen, (int)a3);
        }
        if ((r = recoit(f, s, &m, (int)a3, adr, &nadr)) < 0) return r;
        struct msghdr *u = (void *)a2;
        if (!user_ok(a2, sizeof m, 1)) return -EFAULT;
        if (u->msg_name && nadr && copyout((u64)u->msg_name, adr, u->msg_namelen < (u32)nadr ? u->msg_namelen : (u32)nadr)) return -EFAULT;
        if (u->msg_name) u->msg_namelen = nadr;
        u->msg_controllen = m.msg_controllen; u->msg_flags = m.msg_flags;
        return r;
    }
    case SYS_shutdown:
        if ((int)a2 < SHUT_RD || (int)a2 > SHUT_RDWR) return -EINVAL;
        if (!s->connecte) return -ENOTCONN;
        if (a2 != SHUT_WR) s->ferme_l = 1;
        if (a2 != SHUT_RD) { s->ferme_e = 1; if (s->pair && a_connexion(s)) s->pair->fin = 1, reveiller(s->pair); }
        reveiller(s);
        if (s->pair) reveiller(s->pair);
        return 0;
    case SYS_getsockname:
        if (!s->adr_n) { sa_family_t fam = s->domaine; if (s->domaine == AF_INET) pose_inet(adr, 0, 0); else memcpy(adr, &fam, sizeof fam); return adresse_rend(adr, s->domaine == AF_INET ? sizeof(struct sockaddr_in) : sizeof fam, a2, a3); }
        return adresse_rend(s->adr, s->adr_n, a2, a3);
    case SYS_getpeername:
        if (!s->connecte || (a_connexion(s) && !s->pair)) return -ENOTCONN;
        if (!s->pair_n) { sa_family_t fam = s->domaine; memcpy(adr, &fam, sizeof fam); return adresse_rend(adr, sizeof fam, a2, a3); }
        return adresse_rend(s->adr_pair, s->pair_n, a2, a3);
    case SYS_setsockopt: return option_pose(s, (int)a2, (int)a3, a4, a5);
    case SYS_getsockopt: return option_lit(s, (int)a2, (int)a3, a4, a5);
    }
    return -ENOSYS;
}

long sock_appel(struct cadre *c)
{
    struct sock *s, *t; long r;
    if (c->rax == SYS_socket) {
        if ((r = sock_cree((int)c->rdi, (int)c->rsi, (int)c->rdx, &s))) return r;
        if ((r = installe(s, (int)c->rsi)) < 0) sock_ferme(s);
        return r;
    }
    if (c->rax == SYS_socketpair) {
        int fds[2];
        if ((int)c->rdi != AF_UNIX) return (int)c->rdi == AF_INET ? -EOPNOTSUPP : -EAFNOSUPPORT;
        if (!user_ok(c->r10, sizeof fds, 1)) return -EFAULT;
        if ((r = sock_cree((int)c->rdi, (int)c->rsi, (int)c->rdx, &s))) return r;
        if ((r = sock_cree((int)c->rdi, (int)c->rsi, (int)c->rdx, &t))) { sock_ferme(s); return r; }
        s->pair = t; t->pair = s; s->connecte = t->connecte = 1;
        if ((r = installe(s, (int)c->rsi)) < 0) { sock_ferme(s); sock_ferme(t); return r; }
        fds[0] = r;
        if ((r = installe(t, (int)c->rsi)) < 0) { sock_ferme(t); struct file *f = cur->fd[fds[0]]; cur->fd[fds[0]] = NULL; file_lache(f); return r; }
        fds[1] = r;
        return copyout(c->r10, fds, sizeof fds) ? -EFAULT : 0;
    }
    struct file *f = fd_get((int)c->rdi);
    if (!f) return -EBADF;
    if (!f->sock) return -ENOTSOCK;
    f->refs++; moi->tenu = f;
    r = sur_prise(c, f);
    moi->tenu = NULL; file_lache(f);
    return r;
}
