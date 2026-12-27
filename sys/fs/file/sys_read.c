static long pipe_lit(struct file *f, u64 ubuf, u64 n)
{
    struct pipe *p = f->pipe;
    while (p->lu == p->ecrit) {
        if (!p->ecrivains || !n) return 0;
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (dormir(p)) return -ERESTART;
    }
    u64 i = 0;
    for (; i < n && p->lu != p->ecrit; i++) ((char *)ubuf)[i] = p->buf[p->lu++ % PIPE_BUF];
    reveiller(p);
    return (long)i;
}
static long pipe_ecrit(struct file *f, u64 ubuf, u64 n)
{
    struct pipe *p = f->pipe;
    u64 i = 0;
    while (i < n) {
        if (!p->lecteurs) { signal_envoie(cur, SIGPIPE); return -EPIPE; }
        u32 place = PIPE_BUF - (p->ecrit - p->lu);
        /* une ecriture d'au plus PIPE_BUF octets est atomique */
        if (!place || (n <= PIPE_BUF && place < n)) {
            if (f->flags & O_NONBLOCK) return i ? (long)i : -EAGAIN;
            if (dormir(p)) return i ? (long)i : -ERESTART;
            continue;
        }
        while (i < n && p->ecrit - p->lu < PIPE_BUF) p->buf[p->ecrit++ % PIPE_BUF] = ((char *)ubuf)[i++];
        reveiller(p);
    }
    return (long)i;
}

static long read_fichier(struct file *f, u64 buf, u64 n);
long sys_read(int fd, u64 buf, u64 n)
{
    struct file *f = fd_get(fd);
    if (!f || !lisible(f)) return -EBADF;
    f->refs++; moi->tenu = f;
    long r = read_fichier(f, buf, n);
    moi->tenu = NULL; file_lache(f);
    return r;
}
