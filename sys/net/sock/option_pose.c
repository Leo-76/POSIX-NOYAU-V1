/* ---------- options ---------- */
static long option_pose(struct sock *s, int niveau, int nom, u64 u, u64 n)
{
    int v;
    if (niveau == IPPROTO_TCP && nom == TCP_NODELAY && internet(s->domaine) && s->type == SOCK_STREAM) {
        if (n < sizeof v || copyin(&v, u, sizeof v)) return -EINVAL;
        s->nodelay = v != 0;                  /* rien n'est jamais retarde sur la boucle locale */
        return 0;
    }
    if (niveau == IPPROTO_IPV6 && nom == IPV6_V6ONLY && s->domaine == AF_INET6) {
        if (n < sizeof v || copyin(&v, u, sizeof v)) return -EINVAL;
        return v ? 0 : -EOPNOTSUPP;           /* pas de double pile */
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
