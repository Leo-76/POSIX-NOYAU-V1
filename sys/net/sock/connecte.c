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
    if (!a_moi(a)) return -EADDRNOTAVAIL;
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
    if (!a_moi(x->sin_addr.s_addr)) return -ENETUNREACH;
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
    if (s->domaine == AF_INET && conf.adresse && !a_moi(((const struct sockaddr_in *)adr)->sin_addr.s_addr)) {
        if (s->type != SOCK_DGRAM) return s->connecte ? -EISCONN : s->ecoute ? -EOPNOTSUPP : tcp_connecte(f, s, adr, n);
        if (!s->lie && (r = port_libre(s, 0))) return r;
        memcpy(s->adr_pair, adr, ADRMAX); s->pair_n = n; s->pair = NULL; s->connecte = 1;
        return 0;
    }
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
