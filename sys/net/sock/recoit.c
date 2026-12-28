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
                if (s->tcp) tcp_fenetre(s);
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
