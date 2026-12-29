int poll_etat(struct file *f, int voulu)
{
    struct pipe *p = f->pipe;
    int r = 0;
    if (f->gl) r = gl_etat(f);
    else if (f->sock) {
        int s = sock_poll(f->sock);
        if (s & 1) r |= POLLIN | POLLRDNORM;
        if (s & 4) r |= POLLHUP;
        if (s & 8) r |= POLLERR;
        if (s & 2) r |= POLLOUT | POLLWRNORM;
    } else if (p) {
        int lecture = (f->flags & O_ACCMODE) != O_WRONLY, ecriture = (f->flags & O_ACCMODE) != O_RDONLY;
        if (lecture && p->lu != p->ecrit) r |= POLLIN | POLLRDNORM;
        if (lecture && !ecriture && !p->ecrivains) r |= POLLHUP;
        if (ecriture && !p->lecteurs) r |= POLLERR;
        else if (ecriture && p->ecrit - p->lu < PIPE_BUF) r |= POLLOUT | POLLWRNORM;
    } else if (!f->kq) {
        if (pret(f, 0)) r |= POLLIN | POLLRDNORM;
        if (pret(f, 1)) r |= POLLOUT | POLLWRNORM;
    }
    return r & (voulu | POLLERR | POLLHUP);
}
static long attend_poll(u64 u, u64 nb, int borne, u64 fin)
{
    struct pollfd v[OPEN_MAX * 2];
    if (nb > OPEN_MAX * 2) return -EINVAL;
    if (nb && copyin(v, u, nb * sizeof *v)) return -EFAULT;
    for (;;) {
        int n = 0;
        for (u64 i = 0; i < nb; i++) {
            struct file *f = v[i].fd >= 0 && v[i].fd < OPEN_MAX ? fd_get(v[i].fd) : NULL;
            v[i].revents = v[i].fd < 0 ? 0 : !f ? POLLNVAL : poll_etat(f, v[i].events);
            if (v[i].revents) n++;
        }
        if (n || (borne && tics >= fin)) {
            if (nb && copyout(u, v, nb * sizeof *v)) return -EFAULT;
            return n;
        }
        moi->reveil = tics + 1;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe) return -EINTR;
    }
}
long sys_poll(u64 u, u64 nb, i64 ms) { return attend_poll(u, nb, ms >= 0, ms > 0 ? tics + (ms * HZ + 999) / 1000 : tics); }
