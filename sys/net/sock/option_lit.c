static long option_lit(struct sock *s, int niveau, int nom, u64 u, u64 ulen)
{
    union { int i; struct timeval t; struct linger l; } v;
    u32 n = sizeof v.i;
    memset(&v, 0, sizeof v);
    if (niveau == IPPROTO_TCP && nom == TCP_NODELAY) v.i = s->nodelay;
    else if (niveau == IPPROTO_IPV6 && nom == IPV6_V6ONLY && s->domaine == AF_INET6) v.i = 1;
    else if (niveau != SOL_SOCKET) return -ENOPROTOOPT;
    else switch (nom) {
    case SO_TYPE: v.i = s->type; break;
    case SO_DOMAIN: v.i = s->domaine; break;
    case SO_PROTOCOL: v.i = s->protocole ? s->protocole : !internet(s->domaine) ? 0 : s->type == SOCK_STREAM ? IPPROTO_TCP : IPPROTO_UDP; break;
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
