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
