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
        if (a2 != SHUT_RD && s->tcp) { s->ferme_e = 1; tcp_ferme_emission(s); }
        if (a2 != SHUT_RD) { s->ferme_e = 1; if (s->pair && a_connexion(s)) s->pair->fin = 1, reveiller(s->pair); }
        reveiller(s);
        if (s->pair) reveiller(s->pair);
        return 0;
    case SYS_getsockname:
        if (!s->adr_n) { sa_family_t fam = s->domaine; if (internet(s->domaine)) pose_ip(s->domaine, adr, 0, 0); else memcpy(adr, &fam, sizeof fam); return adresse_rend(adr, internet(s->domaine) ? taille_adr(s->domaine) : sizeof fam, a2, a3); }
        return adresse_rend(s->adr, s->adr_n, a2, a3);
    case SYS_getpeername:
        if (!s->connecte || (a_connexion(s) && !s->pair && !s->tcp)) return -ENOTCONN;
        if (!s->pair_n) { sa_family_t fam = s->domaine; memcpy(adr, &fam, sizeof fam); return adresse_rend(adr, sizeof fam, a2, a3); }
        return adresse_rend(s->adr_pair, s->pair_n, a2, a3);
    case SYS_setsockopt: return option_pose(s, (int)a2, (int)a3, a4, a5);
    case SYS_getsockopt: return option_lit(s, (int)a2, (int)a3, a4, a5);
    }
    return -ENOSYS;
}
