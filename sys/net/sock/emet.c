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
    if (s->tcp) return tcp_emet(f, s, m, total, drapeaux);
    if (s->type == SOCK_DGRAM && s->domaine == AF_INET && conf.adresse) {
        const struct sockaddr_in *x = (const void *)(adr ? adr : s->adr_pair);
        if ((adr || s->connecte) && !a_moi(x->sin_addr.s_addr)) {
            u32 d = x->sin_addr.s_addr;
            if ((d == 0xffffffffu || d == (conf.adresse | ~conf.masque)) && !(s->options >> SO_BROADCAST & 1)) return -EACCES;
            return udp_envoie(s, d, x->sin_port, m, total);
        }
    }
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
